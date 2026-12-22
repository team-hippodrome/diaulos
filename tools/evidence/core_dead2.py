#!/usr/bin/env python3 -I
"""Proves that three more core gates of the coverage ledger never open in the US game.

Usage: ROM=/path/to/baserom.z64 tools/evidence/core_dead2.py

1. TextRenderer_DrawString > TextRenderer_DrawGlyphLarge (95C0.c): the large glyph path is taken for mode 1, the
   `StageContext_IsHighResolution()` argument of TextRenderer_FlushQueuedStrings, and DrawString is only called from there,
   once per node of the two text queues. D_80087314 (persistent strings) is only filled by TextRenderer_QueuePersistentString,
   which nothing calls (core_gates.py item 1). D_80087310 is only filled by HAL_Printf, whose callers are func_800034E4 and
   func_8000B0F0 (called only under D_80087230 != 0, a word that only the never-called Profiler_SetDisplayModes stores;
   shutdown_profiler.py) and func_8FA00AC8 of fragment 75, a debug fragment that nothing loads: no source names
   fragment75_ROM_START, and no word of the ROM or of its Yay0 blobs holds its ROM addresses (0x364500, 0x3667F0). The queue is
   always empty in the retail game, so DrawString never runs. (The debug ROM of tools/make_debug_rom.py patches the
   Options entry to load fragment 75: the debug_crash_ogawanoyu replay does that and so reaches HAL_Printf and DrawString,
   but with mode 0; it is no retail path.)
2. Game_Thread > Game_State12_Nop (65820.c): state 12 is entered only by Game_SetState(0xC) in func_80065220 case 0. That
   function is called only by func_80065A18, with the middle byte of the command of func_800657B0 when its low byte is 2. The
   command comes from the title screen, fragment16_main > func_82001A78, which has low byte 2 only if D_82001EC4 != 0, and
   D_82001EC4 is only ever assigned 0 (title_screen.py). Every other Game_SetState argument is a literal other than 12 (or
   18/1 for Mobile Stadium). Not covered: the host's PORT_BOOT_SCENE (src/port/boot_scene.cpp), which forces a title command
   and so can reach state 12 in the port. The debug ROM (tools/make_debug_rom.py) is no retail path either.
3. PokeIcon_RequestBackgroundForObject > PokeIcon_WaitBackgroundLoad (3FBE0.c): the call needs `request->flags & 0x20`. The
   only request is D_84193DD8 (battle engine), and its flags byte is bzeroed, or-ed with 0x80 / 0x40 / 0x10, or masked with
   ~0x10 / ~0xE0: nothing sets bit 0x20.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()
P.rom_words()
rom = P._rom_cache["rom"]


def only(name, expect, what=None):
    got = sorted(set((r[0], r[3]) for r in src.uses(name)))
    ok(got == sorted(expect), "%s is used only by %s: %s" % (name, what or expect, got))


print("1. TextRenderer_DrawGlyphLarge")
only("TextRenderer_DrawGlyphLarge", [("game/src/95C0.c", "TextRenderer_DrawString")])
only("TextRenderer_DrawString", [("game/src/95C0.c", "TextRenderer_FlushQueuedStrings")])
only("TextRenderer_FlushQueuedStrings", [("game/src/8470.c", "StageLoader_SetupFrame")])
for n in ("TextRenderer_DrawGlyphLarge", "TextRenderer_DrawString", "TextRenderer_FlushQueuedStrings", "HAL_Printf",
          "TextRenderer_QueuePersistentString", "func_800034E4", "func_8000B0F0", "func_8FA00AC8", "func_8FA00E2C"):
    ok(P.rom_hits(n) in (0, None), "no ROM word holds %s's address (%s)" % (n, P.rom_hits(n)))
body = "\n".join(src.files["game/src/95C0.c"])
ok(re.search(r"if \(arg3 == 1\) \{[^}]*TextRenderer_DrawGlyphLarge", body) is not None or
   re.search(r"==\s*1[^;]*\)\s*\{?[^}]*TextRenderer_DrawGlyphLarge", body, re.S) is not None,
   "TextRenderer_DrawString calls the large glyph for mode 1")
w = sorted(set((r[0], r[3]) for r in src.uses("D_80087310") if re.search(r"D_80087310\s*=[^=]", r[2])))
ok(w == [("game/src/95C0.c", "HAL_Printf"), ("game/src/95C0.c", "TextRenderer_FlushQueuedStrings")],
   "D_80087310 is assigned only by HAL_Printf (a node) and the flush (NULL): %s" % w)
w = sorted(set((r[0], r[3]) for r in src.uses("D_80087314") if re.search(r"D_80087314\s*=[^=]", r[2])))
ok(w == [("game/src/95C0.c", "TextRenderer_ClearQueuedStrings"), ("game/src/95C0.c", "TextRenderer_QueuePersistentString")],
   "D_80087314 is assigned only by QueuePersistentString and the clear: %s" % w)
ok(not src.uses("TextRenderer_QueuePersistentString"), "nothing calls TextRenderer_QueuePersistentString")
ok([r[2] for r in src.uses("D_80087314") if r[3] == "TextRenderer_ClearQueuedStrings" and re.search(r"D_80087314\s*=[^=]", r[2])] == ["D_80087314 = NULL;"],
   "the clear only stores NULL")
hp = sorted(set((r[0].split("/")[-1], r[3]) for r in src.uses("HAL_Printf")))
ok(hp == [("3E40.c", "func_800034E4"), ("AC80.c", "func_8000B0F0"), ("fragment75_code.c", "func_8FA00AC8")], "HAL_Printf callers: %s" % hp)
only("func_800034E4", [("game/src/8470.c", "StageLoader_SetupFrame")])
only("func_8000B0F0", [("game/src/8470.c", "StageLoader_SetupFrame")])
t = "\n".join(src.files["game/src/8470.c"])
ok("if (D_80087230 != 0) { func_8000B0F0(); }" in t and "if (D_80087230 != 0) { if (D_80087234 != 0) { func_800034E4(" in t,
   "both are guarded by D_80087230 != 0 (never set: shutdown_profiler.py)")
st = sorted(set((r[0], r[3]) for r in src.refs("D_80087230") if re.search(r"D_80087230\s*=[^=]", r[2])))
ok(all(f == "Profiler_SetDisplayModes" for _, f in st), "D_80087230 is assigned only by Profiler_SetDisplayModes: %s" % st)
ok(not src.uses("Profiler_SetDisplayModes"), "nothing calls Profiler_SetDisplayModes")
ok(P.rom_hits("Profiler_SetDisplayModes") in (0, None), "no ROM word holds Profiler_SetDisplayModes' address")
ok(int.from_bytes(rom[0x87E30:0x87E34], "big") == 0, "ROM initial D_80087230 (0x87E30) is 0")
ok(sorted(set(r[3] for r in src.uses("func_8FA00E2C"))) == ["func_8FA017B8"], "func_8FA00E2C is called only inside fragment 75 (func_8FA017B8)")
f75 = [k for k in src.files if k.endswith("fragment75_code.c")]
ok(len(f75) == 1, "fragment 75's code: %s" % f75)
own = [r for r in src.refs("fragment75_ROM_START") + src.refs("fragment75_ROM_END")]
ok(not own, "no source names fragment75_ROM_START/END: %s" % [(r[0], r[1]) for r in own])
for a in (0x364500, 0x3667F0):
    pat = a.to_bytes(4, "big")
    n = 0
    for b in P.rom_words():
        i = b.find(pat)
        while i >= 0:
            n += i % 4 == 0
            i = b.find(pat, i + 1)
    ok(n == 0, "no word of the ROM or its Yay0 blobs equals 0x%X (fragment 75 bound): %d" % (a, n))
# fragment 75's functions that would load it from elsewhere: Fragment_Load calls name a ROM start symbol
loads = set()
for rel, lines in src.files.items():
    for ln, a in P.call_args(lines, "Fragment_Load") + P.call_args(lines, "Fragment_LoadAndCall"):
        loads.update(re.findall(r"fragment(\d+)_ROM_START", " ".join(a)))
ok("75" not in loads, "no Fragment_Load / Fragment_LoadAndCall names fragment 75 (loaded fragments: %s)" % sorted(map(int, loads)))

print("2. Game_State12_Nop")
only("Game_State12_Nop", [("game/src/65820.c", "Game_Thread")])
ok(P.rom_hits("Game_State12_Nop") in (0, None), "no ROM word holds Game_State12_Nop's address")
t = "\n".join(src.files["game/src/65820.c"])
ok("case 12: Audio_SetModeBlocking(0x1E, 0, 0); Game_State12_Nop(); break;" in t, "state 12 runs only Game_State12_Nop")
args = []
for rel, lines in src.files.items():
    for ln, a in P.call_args(lines, "Game_SetState"):
        args.append((rel, ln, a[0]))
lit = [(r, l, a) for r, l, a in args if re.fullmatch(r"(0x[0-9A-Fa-f]+|\d+)", a)]
ok(sorted(set(a for _, _, a in lit if int(a, 0) == 12)) == ["0xC"], "the only literal 12 passed to Game_SetState: %s" % [(r, l) for r, l, a in lit if int(a, 0) == 12])
ok([(r, l) for r, l, a in lit if int(a, 0) == 12] == [("game/src/65E20.c", 42)], "it is at 65E20.c:42")
other = [(r, l, a) for r, l, a in args if (r, l, a) not in lit and not re.match(r"(s32|int)\b", a) and a != "s.a"]
ok(all(a == "Port_Enh_MobileStadiumEnabled() ? 18 : 1" for _, _, a in other), "every other argument is a literal or the Mobile Stadium 18/1: %s" % other)
hostargs = [(r, l, a) for r, l, a in args if a == "s.a"]
ok([(r, l) for r, l, a in hostargs] == [("src/port/boot_scene.cpp", 146)], "the host-only PORT_BOOT_SCENE passes a variable: %s" % hostargs)
only("func_80065220", [("game/src/65E20.c", "func_80065A18"), ("src/port/boot_scene.cpp", "Port_BootSceneCommand")])
ok(P.rom_hits("func_80065220") in (0, None), "no ROM word holds func_80065220's address")
b = "\n".join(src.files["game/src/65E20.c"])
ok(re.search(r"switch \(low_byte\) \{\s*case 2:\s*func_80065220\(middle_byte, high_byte\);", b) is not None, "func_80065220 runs for low byte 2 only")
ok(re.search(r"case 0:\s*Game_SetState\(0xC\);", b) is not None, "state 12 is set by case 0 (middle byte 0)")
only("func_800657B0", [("game/src/65E20.c", "func_80065A18")])
ok("return Fragment_LoadAndCall(((u32)((s32)&D_82000000 & 0x0FF00000) >> 20) - 0x10,\n        &fragment16_ROM_START, &fragment17_ROM_START, 0, 0);" in b
   or "&fragment16_ROM_START, &fragment17_ROM_START, 0, 0);" in b, "retail func_800657B0 returns what the title fragment (16) returns")
tl = "\n".join(src.files["game/src/fragments/title_screen/fragment16_10E250.c"])
ok(re.search(r"s32 func_82001A78\(void\) \{\s*s32 result;\s*if \(D_82001EC4 != 0\) \{\s*result = \(D_82001EAC & 0xFF\) << 8;\s*result \|= 2;", tl) is not None,
   "func_82001A78 sets low byte 2 only when D_82001EC4 != 0")
ok(re.search(r"return func_82001A78\(\);", tl) is not None, "fragment16_main returns func_82001A78()")
wr = [(r[0], r[1], r[2]) for r in src.refs("D_82001EC4") if re.search(r"D_82001EC4\s*(=[^=]|\|=|&=|\+\+|--|\+=|-=)|&D_82001EC4|\(u\w+ \*\)\s*&D_82001EC4", r[2])]
ok([x[2] for x in wr] == ["D_82001EC4 = 0;"], "D_82001EC4 is only ever assigned 0 (and its address is never taken): %s" % wr)
ok(P.func_addr("func_82001A78") is not None and P.rom_hits("func_82001A78") in (0, None), "no ROM word holds func_82001A78's address")

print("3. PokeIcon_WaitBackgroundLoad")
only("PokeIcon_WaitBackgroundLoad", [("game/src/3FBE0.c", "PokeIcon_RequestBackgroundForObject")])
ok(P.rom_hits("PokeIcon_WaitBackgroundLoad") in (0, None), "no ROM word holds PokeIcon_WaitBackgroundLoad's address")
t = "\n".join(src.files["game/src/3FBE0.c"])
ok(re.search(r"if \(request->flags & 0x20\) \{\s*PokeIcon_WaitBackgroundLoad\(", t) is not None, "the call sits under request->flags & 0x20")
# every store to a request's flags in the three files that handle SceneBackgroundRequest
mask = lambda s: s
stores = []
for rel in ("game/src/3FBE0.c", "game/src/fragments/battle_engine/fragment79_372DE0.c", "game/src/fragments/battle_engine/fragment79_380A00.c"):
    for i, l in enumerate(src.files[rel]):
        for m in re.finditer(r"(request|arg0)->flags\s*(\|=|&=|=(?!=))\s*([^;,]*)", l):
            stores.append((rel.split("/")[-1], i + 1, m.group(0)))
ok(len(stores) == 7, "the flags stores of a SceneBackgroundRequest (3FBE0.c, 372DE0.c): %s" % stores)
for f, i, s in stores:
    ok(not re.search(r"\|=\s*0x(20|60|A0|E0)\b", s) and "0x20" not in s.replace("~0xE0", ""),
       "%s:%d %s does not set bit 0x20" % (f, i, s))
b8 = [(r[0], r[1], r[2]) for r in src.uses("D_84193DD8")]
ok(all(re.search(r"&D_84193DD8|D_84193DD8\.flags &", r[2]) for r in b8), "D_84193DD8 is only passed by address or read: %s" % [(x[0].split('/')[-1], x[1]) for x in b8])
for fn in ("func_84103640", "func_84103694", "func_841036E8", "func_8410373C"):
    cs = [(rel, ln, a) for rel, lines in src.files.items() for ln, a in P.call_args(lines, fn)
          if not (rel.endswith("fragment79_372DE0.c") and ln < 80)]
    cs = [c for c in cs if " " not in c[2][0].replace("& ", "&")]
    ok(all(c[2][0] == "&D_84193DD8" or c[2][0] == "arg0" for c in cs), "%s is called with &D_84193DD8 only: %s" % (fn, [(c[0].split('/')[-1], c[1], c[2][0]) for c in cs]))
bad = [(x, y) for x, y in ((r[0], r[1]) for r in src.refs("SceneBackgroundRequest")) if not x.endswith((".c", ".h"))]
ok(not bad, "no host code touches SceneBackgroundRequest")
ok(not src.uses("D_84193DDC"), "the old alias D_84193DDC (= D_84193DD8 + 8) is used nowhere")

ok.finish()
