#!/usr/bin/env python3 -I
"""Plays one route on the port and on ares with the same input and saves the pictures at its checkpoints.

Usage: tools/screen_diff/run.py <route file> <out dir> [--port-only | --ares-only | --reuse-ares] [--window B,A] [--port-env K=V ...]
       tools/screen_diff/run.py <route file> <out dir> --emit-rec    only write <out>/port.rec and <out>/port.env (no game, no ROM)

The route (tools/screen_diff/routes/*.route) is a list of tokens, counted in VI frames from power-on, as tools/tour.py:
  A B Z START L R UP DOWN LEFT RIGHT CU CD CL CR, A+B ...   tap (held 6 frames, then 1 idle)
  A@2, hold:A@3:30 ...                                     the same on controller 2, 3 or 4 (a route that names one
                                                           plugs in controllers 1 to the highest it names, on both sides)
  hold:A:30                                                hold 30 frames (then 1 idle)
  press:UP:60                                              hold 60 frames from here without moving on: the next
                                                           tokens (taps, waits, shots) happen while it is held
  stick:40:0:30                                            tilt the stick to x 40, y 0 (-128..127) for 30 frames (then
                                                           1 idle; the port only: ares runs get no stick)
  <number>                                                 wait that many frames
  shot:<label>                                             a checkpoint: capture this frame on both sides
  sync:<event>                                             a sync point: each side waits here until its game reaches
                                                           the event, then goes on counting frames (events: cmd = the
                                                           engine asks for 1P's action, about 100 frames before the
                                                           command menu takes input; move = a
                                                           move's presentation starts ("X used Y!"); anim1 = the
                                                           same for a move of 1P's Pokémon; seed = a mini-game seeds
                                                           its random numbers, i.e. it has loaded (not all of them do); load = a mini-game's
                                                           fragment is mapped, i.e. it starts loading);
                                                           put it right after the press that leads to the event
and header lines:
  @sram <file>         start from this Stadium 2 SRAM (32 KiB, N64 byte order; relative to the route file or $DIAULOS_SAVES);
                       default: a blank save on both sides (ares gets an erased flash chip, so saves made during
                       the route are read back as on a console)
  @flash <file>        start the port from this flash image (128 KiB, the port's own diaulos.flash, host byte order;
                       relative to the route file or $DIAULOS_SAVES). Port only: its records are host order, so ares
                       gets no copy (run with --port-only)
  @save <edit>...      start from a flash save with the progress record edited by tools/save_editor.py (the debug
                       Back Up Editor's fields): ROUND:PRESET (round1:rival), ROUND.FIELD=VALUE (round1.pokecup=15),
                       academy=N (the first N Academy classes cleared, which opens the next one), or academy.class0=1 /
                       academy.item3=1 / academy.medals=7 (the Academy's completion bytes: all three activities of class 0, or one; the medal bits);
                       both sides get the same save (ares through ARES_REF_FLASH)
  @gb <name> [<save>]  a Transfer Pak with the Game Boy ROM $GB_ROM_<NAME> and the save $GB_SAV_<NAME> (if set), or
                       with <save>, $GB_SAV_<NAME>_<SAVE> (e.g. `@gb green lab`: $GB_SAV_GREEN_LAB, the Lab routes' save)
                       ares gets $GB_ARES_ROM_<NAME> and $GB_ARES_SAV_<NAME>[_<SAVE>] instead when set: a Japanese or Korean
                       cartridge the port presents as a western one (Japanese/Korean Gold/Silver/Crystal) is
                       compared with the US game holding the save the port presents (tools/gb_gen2_convert.cpp to-western)
  @gbsave <file>       the save of @gb is this file of the repository (replays/gb/<name>.sav, made by tools/gb_saves.py)
                       instead of $GB_SAV_<NAME>; --emit-rec writes PORT_GB_SAVE=<file> into port.env. @gbsave2: for @gb2
  @gb2 <name> [<save>] the same for a second Transfer Pak, in controller 2 (the Lab's trade needs two paks). ares
                       gets it too (each pak holds its own cartridge with tools/ares_ref/ares-multi-transfer-pak.patch)
  @window <before> <after>  the ares frames kept around each checkpoint (default 12 before, 120 after): the port is
                       usually ahead of ares after a load (it loads faster, e.g. the P-OS "NOW LOADING" screen), so
                       tools/screen_diff/compare.py compares the port picture with each of these and keeps the closest;
                       the offset it picked is reported (timing, not rendering)
  @ares_delay <n>      centre ares's window n frames after each checkpoint (default 0). The N64 shows what the game
                       decided 3-4 VI frames later than the port does (its display list is drawn and swapped in over
                       the next frames; the port draws it at once), and the port's battle loads finish a game frame
                       sooner, so after a battle sync point ares's picture of the same moment comes about 6-9 frames
                       later (tools/move_anim uses 4 with a wider window)
  @boot_offset <n>     port frame = ares frame + n for checkpoints before the first press (default -165: the port
                       skips the N64's boot and runs the intro a few percent fast, so it is that far ahead of ares
                       until the first input; presses happen on the same frame on both sides, and the game waits for
                       them, which lines the two up again)
  @rng <seed>          seed the battle's (and Pokémon Quiz's and the mini-games') random numbers alike on both sides (PORT_XCHECK_RNG / ARES_REF_XCHECK_RNG:
                       Battle_InitState's osGetCount seed; guRandom and the LCG func_8003570C restart at each battle
                       and each move's presentation); without it battles differ, since both games time their random
                       numbers with the CPU counter. The seeds drawn go to <out>/port_rng.txt and <out>/ares_rng.txt
                       (run.py compares them). Mini-games and battles: ares runs first and records the console's
                       timing after each mini-game's fragment (or the battle engine's) is mapped (<out>/ares_retraces.txt: how many retraces each game
                       frame took, and when it ended); the port's frames then take as long (PORT_RETRACES /
                       ARES_REF_RETRACES), so lag frames and the ~40 frames ares spends loading happen on both sides and
                       presses and pictures land on the same game frames. Mystery Gift: its gift roll's seed and
                       Credits_RandomRange (the girl's own item and replies) come from seeded streams too. Put a sync:load on the press that starts the
                       mini-game's loading (e.g. "A sync:load 400 shot:instructions") so the recording starts at the
                       same route frame on both sides
  @moves1 <m1>,<m2>,<m3>,<m4>  every Pokémon of 1P gets these moves (Gold/Silver move ids, tools/move_anim/moves.tsv;
                       0 = none) when the battle starts (PORT_XCHECK_MOVES1 / ARES_REF_MOVES1)
  @moves2 <m1>,...     the same for side 2 (the COM): e.g. 150 (Splash) so that only 1P's moves animate
  @species1 <s1>,...,<s6> / @species2 ...  side 1's / 2's party rows (team order) become these species when the
                       battle starts (0 = unchanged; stats and moves stay): PORT_XCHECK_SPECIES1 / ARES_REF_SPECIES1
  @hp1 <1..100> / @hp2 <1..100>  initial HP percentage for every party member on that side
  @status1 <byte> / @status2 <byte>  initial status byte (e.g. 3 = asleep for three turns)
  @effect_clock <0..65535>  deterministic render-clock phase at each move presentation (requires @rng)
  @effect_clock_ready <0..65535>  also reset at first effect-assets-ready after presentation (requires @rng)
  @mobile <file>       the first cartridge's Mobile Stadium data (<save>.mobile) is a copy of <file>, and its
                       .steer file of <file>.steer when there is one (tools/showdown_replay); port only
  @replay <file>       a Pokémon Showdown replay (.html or log) in the settings directory's replays folder,
                       as if dropped onto the window: Mobile Stadium > Battle Data > N64 Game Pak lists it; port only
  @hit                 every move hits: the hit check's accuracy roll counts as 0 on both sides (PORT_XCHECK_HIT /
                       ARES_REF_HIT; the roll is still drawn, so the random numbers after it stay the same)
  @effect              every move's side effect happens (a lowered or raised stat, a burn...): the effect chance roll
                       (BattleAnim_Table_84186004_050) counts as 0 on both sides (PORT_XCHECK_EFFECT / ARES_REF_EFFECT;
                       still drawn, as @hit's)
# starts a comment.

The port runs hidden at 640x480 (PORT_RESOLUTION=2x, 4:3; SCREEN_DIFF_PORT_RESOLUTION overrides it), lockstep at full
speed, from a recording with every current behaviour switch on. ares runs
tools/ares_ref (build it with tools/ares_ref/build.sh). Pictures go to <out>/port/<label>.ppm and
<out>/ares/<label>/f_<frame>.png; nothing goes into the repository (the pictures are the game's own: keep them out of
git). Environment: ROM (Pokemon Stadium 2 (USA) .z64, or the debug menu patched copy: tools/debug_menu), PORT_BIN (default build/diaulos), ARES_REF_BUILD and
ARES_REF_SRC (default build/ares/{build,ares}).
"""
import json, os, runpy, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
BUTTONS = {"A": 0x8000, "B": 0x4000, "Z": 0x2000, "START": 0x1000, "UP": 0x0800, "DOWN": 0x0400, "LEFT": 0x0200,
           "RIGHT": 0x0100, "L": 0x0020, "R": 0x0010, "CU": 0x0008, "CD": 0x0004, "CL": 0x0002, "CR": 0x0001,
           "LZ": 0x0040}  # LZ: the port's extra button (DiaulosPort.h PORT_BTN_LZ); ares does not get it


def parse_route(path):
    """-> dict(presses=[(frame, spec, hold)], shots=[(frame, label)], end, sram, gb, window)"""
    r = dict(presses=[], shots=[], sram=None, flash=None, gb=None, gbsav=None, gb2=None, gbsav2=None, gbfile=None, gbfile2=None, window=(12, 120), ares_delay=0, boot_offset=-165, rng=None, save=None, syncs=[], moves=[None, None], species=[None, None], fixture={}, hit=False, effect=False, sticks=[], mobile=None, replays=[])
    frame = 0
    with open(path, encoding="utf-8") as f:
        lines = f.readlines()
    for raw in lines:
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        if line.startswith("@"):
            key, _, val = line[1:].partition(" ")
            val = val.strip()
            if key == "sram":
                cand = [os.path.join(os.path.dirname(os.path.abspath(path)), val)]
                if os.environ.get("DIAULOS_SAVES"):
                    cand.insert(0, os.path.join(os.environ["DIAULOS_SAVES"], val))
                r["sram"] = next((c for c in cand if os.path.exists(c)), cand[-1])
            elif key == "flash":
                cand = [os.path.join(os.path.dirname(os.path.abspath(path)), val)]
                if os.environ.get("DIAULOS_SAVES"):
                    cand.insert(0, os.path.join(os.environ["DIAULOS_SAVES"], val))
                r["flash"] = next((c for c in cand if os.path.exists(c)), cand[-1])
            elif key == "save":
                r["save"] = val.split()
            elif key in ("gb", "gb2"):
                sfx = key[2:]
                r["gb" + sfx], _, sv = val.upper().partition(" ")
                r["gbsav" + sfx] = "GB_SAV_" + r["gb" + sfx] + ("_" + sv.strip() if sv.strip() else "")
            elif key in ("gbsave", "gbsave2"):  # a save file of the repository (replays/gb/...): not $GB_SAV_<NAME>
                r["gbfile" + key[6:]] = val
            elif key == "replay":
                r["replays"].append(os.path.join(os.path.dirname(os.path.abspath(path)), val))
            elif key == "mobile":
                r["mobile"] = os.path.join(os.path.dirname(os.path.abspath(path)), val)
            elif key == "window":
                r["window"] = tuple(int(v) for v in val.split())
            elif key == "ares_delay":
                r["ares_delay"] = int(val)
            elif key == "boot_offset":
                r["boot_offset"] = int(val)
            elif key == "rng":
                r["rng"] = str(int(val, 0))
            elif key == "hit":
                r["hit"] = True
            elif key == "effect":
                r["effect"] = True
            elif key in ("hp1", "hp2", "status1", "status2", "effect_clock", "effect_clock_ready"):
                if key.startswith('effect_clock') and not 0 <= int(val, 0) <= 65535:
                    raise ValueError('%s must be in 0..65535' % key)
                value = int(val, 0)
                if not (1 <= value <= 100 if key.startswith("hp") else
                        0 <= value <= (65535 if key.startswith('effect_clock') else 255)):
                    sys.exit("%s: invalid @%s %s" % (path, key, val))
                r["fixture"][key] = value
            elif key in ("moves1", "moves2"):
                r["moves"][int(key[-1]) - 1] = ",".join(str(int(v, 0)) for v in val.replace(" ", "").split(","))
            elif key in ("species1", "species2"):
                r["species"][int(key[-1]) - 1] = ",".join(str(int(v, 0)) for v in val.replace(" ", "").split(","))
            else:
                sys.exit("%s: unknown header @%s" % (path, key))
            continue
        for tok in line.split():
            if tok.isdigit():
                frame += int(tok)
            elif tok.lower().startswith("shot:"):
                label = tok.split(":", 1)[1]
                if any(l == label for _, l in r["shots"]):
                    sys.exit("%s: checkpoint %s twice" % (path, label))
                r["shots"].append((frame, label))
            elif tok.lower().startswith("sync:"):
                event = tok.split(":", 1)[1]
                if event not in SYNC_EVENTS:
                    sys.exit("%s: unknown sync event %r (known: %s)" % (path, event, " ".join(SYNC_EVENTS)))
                r["syncs"].append((frame, event))
            elif tok.lower().startswith("press:"):
                _, spec, n = tok.split(":")
                mask(spec)
                r["presses"].append((frame, spec.upper(), int(n)))
            elif tok.lower().startswith("stick:"):
                _, x, y, n = tok.split(":")
                r["sticks"].append((frame, int(x), int(y), int(n)))
                frame += int(n) + 1
            elif tok.lower().startswith("hold:"):
                _, spec, n = tok.split(":")
                mask(spec)
                r["presses"].append((frame, spec.upper(), int(n)))
                frame += int(n) + 1
            else:
                mask(tok)
                r["presses"].append((frame, tok.upper(), 6))
                frame += 7
    r["end"] = frame + r["ares_delay"] + r["window"][1] + 2
    first = r["presses"][0][0] if r["presses"] else None
    # At the sync frame the route clock is still waiting for the event. A shot
    # there would capture the preceding command menu and consume the request.
    # The next route tick is the first frame after that event (also on timeout).
    sync_frames = {f for f, _ in r["syncs"]}
    r["port_shots"] = [(f + 1 if f in sync_frames else
                        f + r["boot_offset"] if first is None or f <= first else f, l)
                       for f, l in r["shots"]]
    if any(k.startswith('effect_clock') for k in r['fixture']) and r['rng'] is None:
        raise ValueError('effect clock fixture requires @rng for determinism')
    return r


SYNC_EVENTS = ("cmd", "move", "anim1", "exec1", "record1", "party1", "seed", "load")  # PORT_SYNC events: src/port/xcheck.c (Port_XcheckMoveStart), tools/ares_ref (hooks)


def pad_of(spec):
    """the controller a press is on (1-4): "A+B@2" -> 2"""
    if "@" not in spec:
        return 1
    n = int(spec.split("@", 1)[1])
    if not 1 <= n <= 4:
        sys.exit("controller %d in %r: 1-4" % (n, spec))
    return n


def pads_used(r):
    return max([pad_of(spec) for _, spec, _ in r["presses"]] + [1])


def mask(spec):
    m = 0
    pad_of(spec)
    for n in spec.upper().split("@", 1)[0].split("+"):
        if n not in BUTTONS:
            sys.exit("unknown button %r in %r (known: %s)" % (n, spec, " ".join(BUTTONS)))
        m |= BUTTONS[n]
    return m


def clean_dir(d):
    if os.path.isdir(d):
        shutil.rmtree(d)
    os.makedirs(d)


def make_save(tokens, path, order, base=None):
    """@save tokens -> tools/save_editor.py arguments: ROUND:PRESET or ROUND.FIELD=VALUE"""
    args = [sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "save_editor.py"), path,
            "--order", order] + (["--base", base] if base else [])
    for t in tokens:
        if t.startswith("academy."):
            args += ["--academy", t[len("academy."):]]
        else:
            args += ["--set", t] if "=" in t else ["--preset", t]
    subprocess.run(args, check=True)


def run_port(r, out, extra_env, emit=False):
    rec = os.path.join(out, "port.rec")
    lines = ["# pokestadium input recording v1: frame, then button stick_x stick_y for pads 1-4\n",
             "# game audio\n", "# load waits\n", "# paced logo hold\n", "# tpak timing\n"]
    # the pad at each frame where it changes: every press held then (press: tokens overlap the taps after them)
    edges = sorted({f for f, _, _ in r["presses"]} | {f + hold for f, _, hold in r["presses"]} |
                   {f for f, _, _, _ in r["sticks"]} | {f + n for f, _, _, n in r["sticks"]})
    for e in edges:
        m = [0, 0, 0, 0]
        sx = sy = 0
        for f, spec, hold in r["presses"]:
            if f <= e < f + hold:
                m[pad_of(spec) - 1] |= mask(spec)
        for f, x, y, n in r["sticks"]:
            if f <= e < f + n:
                sx, sy = x, y
        lines.append("%d %d %d %d %d 0 0 %d 0 0 %d 0 0\n" % (e, m[0], sx, sy, m[1], m[2], m[3]))
    lines.append("# end %d\n" % r["end"])
    open(rec, "w").writelines(lines)
    shots = os.path.join(out, "port_raw")
    clean_dir(shots)
    final = os.path.join(out, "port")
    clean_dir(final)
    sram = os.path.join(out, "port.sra")
    if r["sram"]:
        shutil.copyfile(r["sram"], sram)
    elif os.path.exists(sram):
        os.remove(sram)
    home = os.path.join(out, "port_home")  # a fresh settings directory: nothing from earlier runs or the launcher
    clean_dir(home)
    if r["replays"]:
        os.makedirs(os.path.join(home, "replays"))
        for i, rep in enumerate(r["replays"]):
            shutil.copyfile(rep, os.path.join(home, "replays", "%02d-%s" % (i, os.path.basename(rep))))
    # SCREEN_DIFF_PORT_WINDOW=1280x720: the window's size (the shots are the whole window: a 4:3 picture in a wide
    # window shows what is drawn beside it, e.g. the summary bars with PORT_RESOLUTION=window); SCREEN_DIFF_PORT_ASPECT=16:9
    # for a widescreen picture
    # Announcer subtitles are off: ares has none, and their box covered part of the picture in every battle shot
    # and the Mystery Gift roll fix is off: with it, the same @rng seed rolls a different gift than ares (retail) does,
    # and so are sharp portraits (render targets at the window's resolution; ares draws them at 32x32)
    cfg = {"CVars": {"gPort": {"Subtitles": 0}, "gEnhancements": {"MysteryGiftRollFix": 0, "SharpPortraits": 0}}}
    if os.environ.get("SCREEN_DIFF_PORT_WINDOW"):
        ww, wh = (int(v) for v in os.environ["SCREEN_DIFF_PORT_WINDOW"].split("x"))
        cfg["Window"] = {"Width": ww, "Height": wh}
    # SCREEN_DIFF_PORT_CVARS="gEnhancements.ReplayHues=2,gEnhancements.HueChoice=1": integer settings for the run
    for item in filter(None, os.environ.get("SCREEN_DIFF_PORT_CVARS", "").split(",")):
        name, value = item.split("=")
        node = cfg["CVars"]
        *groups, leaf = name.strip().split(".")
        for g in groups:
            node = node.setdefault(g, {})
        node[leaf] = int(value)
    with open(os.path.join(home, "diaulos.cfg.json"), "w") as f:
        json.dump(cfg, f)
        f.write("\n")
    # Stadium 2 saves to the flash: a fresh (erased) one per run, or the port would read build/diaulos.flash, left by
    # earlier runs (White City showed Round 2)
    flash = os.path.join(out, "port.flash")
    # and the enhancements' side files beside it (<flash>.hue / .shiny: the hue choice and LZ's shiny), so each run
    # starts from no choices
    for path in (flash, flash + ".hue", flash + ".shiny", flash + ".glccup"):
        if os.path.exists(path):
            os.remove(path)
    if r["flash"]:
        shutil.copyfile(r["flash"], flash)
        # the Gym Leader Castle Cup format's progress beside it (<flash>.glccup), if the route's save has one
        if os.path.exists(r["flash"] + ".glccup"):
            shutil.copyfile(r["flash"] + ".glccup", flash + ".glccup")
    if r["save"]:
        make_save(r["save"], flash, "port", base=flash if r["flash"] else None)
    env = dict(os.environ, PORT_REPLAY=rec, PORT_STOP_AT=str(r["end"]), PORT_SCREENSHOT_DIR=shots,
               PORT_SHOT_AT=",".join(str(f) for f, _ in r["port_shots"]), PORT_SPEED="max", PORT_HIDDEN_WINDOW="1",
               PORT_SCREENSHOT_NOSTOP="1",  # A shared sync timeout can legitimately wait 6000 retraces.
               PORT_ASPECT=os.environ.get("SCREEN_DIFF_PORT_ASPECT", "4:3"), PORT_UPSCALE="exact",
               PORT_RESOLUTION=os.environ.get("SCREEN_DIFF_PORT_RESOLUTION", "2x"),
               PORT_SRAM_FILE=sram, PORT_FLASH_FILE=flash, PORT_RECORD=os.path.join(out, "port_last.rec"), SHIP_HOME=home)
    env.setdefault("SDL_AUDIO_DRIVER", "dummy")
    # ares (no time.rtc) holds an MBC3 cartridge's clock at day 0, 00:00:00; the port's clock starts there too
    env.setdefault("PORT_GB_RTC", "0")
    if pads_used(r) > 1:
        env["PORT_PADS"] = str(pads_used(r))
    if r["gb"]:
        env["PORT_GB_ROM"] = gb_rom(r["gb"], emit)
        # the battery RAM always lives in <out>: without PORT_GB_SAVE the port writes it next to the ROM, and a later
        # run would then boot with that save
        gbsav = os.path.join(out, "port_gb.sav")
        # the sidecars: Mobile Stadium's records of the cart (<save>.mobile) and a Showdown replay's steer file
        for stale in (gbsav, gbsav + ".mobile", gbsav + ".mobile.steer"):
            if os.path.exists(stale):
                os.remove(stale)
        if r["gbfile"]:
            if emit:
                gbsav = r["gbfile"]
            else:
                shutil.copyfile(os.path.join(ROOT, r["gbfile"]), gbsav)
                if os.path.exists(os.path.join(ROOT, r["gbfile"]) + ".mobile"):  # a preset's Mobile Stadium sidecar
                    shutil.copyfile(os.path.join(ROOT, r["gbfile"]) + ".mobile", gbsav + ".mobile")
        elif not emit and (r["gbsav"] in os.environ or r["gbsav"] != "GB_SAV_" + r["gb"]):
            shutil.copyfile(os.environ[r["gbsav"]], gbsav)
        # @mobile: the cart's Mobile Stadium data (<save>.mobile, and a Showdown replay's .mobile.steer) start as it
        # gives, over a preset's sidecar (never when emitting: gbsav is then the repository's own save)
        if r["mobile"] and not emit:
            for ext in (".mobile", ".mobile.steer"):
                if os.path.exists(gbsav + ext):
                    os.remove(gbsav + ext)
                if os.path.exists(r["mobile"] + ext[len(".mobile"):]):
                    shutil.copyfile(r["mobile"] + ext[len(".mobile"):], gbsav + ext)
        env["PORT_GB_SAVE"] = gbsav
    if r["gb2"]:
        env["PORT_GB_ROM2"] = gb_rom(r["gb2"], emit)
        # the battery RAM always lives in <out>: without PORT_GB_SAVE2 the port writes it next to the ROM, and a later
        # run would then boot with that save
        gbsav = os.path.join(out, "port_gb2.sav")
        for stale in (gbsav, gbsav + ".mobile"):  # the sidecar is Mobile Stadium's records of the cart
            if os.path.exists(stale):
                os.remove(stale)
        if r["gbfile2"]:
            if emit:
                gbsav = r["gbfile2"]
            else:
                shutil.copyfile(os.path.join(ROOT, r["gbfile2"]), gbsav)
                if os.path.exists(os.path.join(ROOT, r["gbfile2"]) + ".mobile"):  # a preset's Mobile Stadium sidecar
                    shutil.copyfile(os.path.join(ROOT, r["gbfile2"]) + ".mobile", gbsav + ".mobile")
        elif not emit and (r["gbsav2"] in os.environ or r["gbsav2"] != "GB_SAV_" + r["gb2"]):
            shutil.copyfile(os.environ[r["gbsav2"]], gbsav)
        env["PORT_GB_SAVE2"] = gbsav
    if r["syncs"]:
        env["PORT_SYNC"] = ",".join("%d:%s" % s for s in r["syncs"])
        env["PORT_SYNC_LOG"] = os.path.join(out, "port_sync.txt")
    if r["rng"]:
        env["PORT_XCHECK_RNG"] = r["rng"]
        # the console's lag, recorded by ares (run first): the port's frames take as many retraces as ares's did
        if os.path.exists(os.path.join(out, "ares_retraces.txt")):
            env["PORT_RETRACES"] = os.path.join(out, "ares_retraces.txt")
    if r["rng"] or any(r["moves"]) or any(r["species"]) or r["fixture"]:
        env["PORT_XCHECK"] = os.path.join(out, "port_rng.txt")
    if r["hit"]:
        env["PORT_XCHECK_HIT"] = "1"
    if r["effect"]:
        env["PORT_XCHECK_EFFECT"] = "1"
    for side, moves in enumerate(r["moves"]):
        if moves:
            env["PORT_XCHECK_MOVES%d" % (side + 1)] = moves
    for side, species in enumerate(r["species"]):
        if species:
            env["PORT_XCHECK_SPECIES%d" % (side + 1)] = species
    for key, value in r["fixture"].items():
        env["PORT_XCHECK_" + key.upper()] = str(value)
    env.update(extra_env)
    if emit:
        # what a stored replay needs beside port.rec (replays/): the game's own settings, not the run's paths
        keys = ("PORT_SYNC", "PORT_PADS", "PORT_GB_ROM", "PORT_GB_ROM2", "PORT_GB_RTC")
        if r["gbfile"]:
            keys += ("PORT_GB_SAVE",)
        if r["gbfile2"]:
            keys += ("PORT_GB_SAVE2",)
        with open(os.path.join(out, "port.env"), "w") as f:
            for k in sorted(env):
                if k == "PORT_GB_RTC" and not (r["gb"] or r["gb2"]):
                    continue  # (set for every run; only a Transfer Pak's clock depends on it)
                if k in keys or k.startswith("PORT_XCHECK_") or k in extra_env:
                    f.write("%s=%s\n" % (k, env[k]))
        return
    binary = os.path.abspath(os.environ.get("PORT_BIN", os.path.join(ROOT, "build", "diaulos")))
    error = None
    hung = None
    try:
        hung = wait_port([binary, os.environ["ROM"]], os.path.dirname(binary), env, os.path.join(out, "port.log"))
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired, OSError) as exc:
        error = exc
        if isinstance(exc, subprocess.CalledProcessError) and exc.output:
            hung = exc.output
    got = sorted(int(f[5:-4]) for f in os.listdir(shots) if f.startswith("stop_") and f.endswith(".ppm"))
    missing = []
    for f, label in r["port_shots"]:
        cand = [g for g in got if g >= f]
        if cand:
            shutil.copyfile(os.path.join(shots, "stop_%05d.ppm" % cand[0]), os.path.join(final, label + ".ppm"))
            open(os.path.join(final, label + ".frame"), "w").write("%d\n" % cand[0])
        else:
            missing.append(label)
    if not os.environ.get("PORT_INTERP_SHOTS"):
        shutil.rmtree(shots)  # (PORT_INTERP_SHOTS: the in-between pictures stay in port_raw/)
    for l in open(os.path.join(out, "port.log"), errors="replace"):
        if l.startswith("*** crash"):  # ([freeze] lines only say a screen stood still, e.g. a menu waiting)
            print("port:", l.strip())
            break
    if hung:
        print("port:", hung)
    if missing:
        print("port: no picture for", " ".join(missing))
    if error:
        raise error


def gb_rom(name, emit):
    """The Game Boy ROM for a @gb name: $GB_ROM_<NAME>; with --emit-rec, a placeholder path (gb/<name>.gb)."""
    if emit:
        return "gb/%s.gb" % name.lower()
    return os.environ["GB_ROM_" + name]


def gb_board(rom):
    """The ares board for a Game Boy ROM, from its cartridge type byte (0x147)."""
    with open(rom, "rb") as f:
        f.seek(0x147)
        kind = f.read(1)[0]
    if kind in (0x0F, 0x10, 0x11, 0x12, 0x13):
        return "MBC3"
    if 0x19 <= kind <= 0x1E:
        return "MBC5"
    return "MBC1"


def wait_port(cmd, cwd, env, log_path):
    """Runs the port until it exits. A port whose picture has not changed for SCREEN_DIFF_PORT_HANG retraces (default
    30000: longer than any sync point waits, a few seconds at PORT_SPEED=max) is hung (e.g. a game thread waiting for a
    message that never comes): it is stopped and "*** hang ..." is added to port.log, so the pictures it took before are
    still kept. Failed or killed processes raise CalledProcessError after logging the reason.
    SCREEN_DIFF_TIMEOUT (seconds, default 3600) stops it in any case."""
    import re, time
    limit = int(os.environ.get("SCREEN_DIFF_PORT_HANG", "30000"))
    deadline = time.time() + int(os.environ.get("SCREEN_DIFF_TIMEOUT", "3600"))
    freeze = re.compile(rb"^\[freeze\] frame (\d+): (?:picture unchanged|no new picture) since frame (\d+)", re.M)
    hung = None
    with open(log_path, "wb") as log:
        p = subprocess.Popen(cmd, cwd=cwd, env=env, stdout=log, stderr=subprocess.STDOUT)
        pos = 0
        while p.poll() is None:
            time.sleep(1)
            with open(log_path, "rb") as f:
                f.seek(pos)
                chunk = f.read()
            pos += chunk.rfind(b"\n") + 1  # whole lines only
            for m in freeze.finditer(chunk[:chunk.rfind(b"\n") + 1]):
                if int(m.group(1)) - int(m.group(2)) >= limit:
                    hung = "*** hang (run.py): picture unchanged since frame %s, stopped at frame %s" % (
                        m.group(2).decode(), m.group(1).decode())
            if hung is None and time.time() > deadline:
                hung = "*** hang (run.py): still running after SCREEN_DIFF_TIMEOUT"
            if hung:
                p.kill()
                p.wait()
                break
    if hung:
        with open(log_path, "a") as log:
            log.write(hung + "\n")
    if hung or p.returncode:
        raise subprocess.CalledProcessError(p.returncode or 1, cmd, output=hung)
    return hung


def run_ares(r, out):
    build = os.environ.get("ARES_REF_BUILD", os.path.join(ROOT, "build", "ares", "build"))
    src = os.environ.get("ARES_REF_SRC", os.path.join(ROOT, "build", "ares", "ares"))
    adir = os.path.join(out, "ares")
    clean_dir(adir)
    w = r["window"]
    lines = []
    # ares frame n is the port's frame n-1 (the port's replay latches frame f's pad for the frame drawn after it)
    for f, spec, hold in r["presses"]:
        # LZ is the port's own button (DiaulosPort.h PORT_BTN_LZ): the N64 has none, so ares does not get it
        names = "+".join(b for b in spec.split("@", 1)[0].split("+") if b.upper() != "LZ")
        if names:
            lines.append("hold %d %d %s %d\n" % (f + 1, f + hold, names, pad_of(spec)))
    for f, label in r["shots"]:
        d = os.path.join(adir, label)
        os.makedirs(d)
        c = f + 1 + r["ares_delay"]
        lines.append("window %d %d %s\n" % (max(1, c - w[0]), c + w[1], d))
    for f, event in r["syncs"]:
        lines.append("sync %d %s\n" % (f + 1, event))
    lines.append("end %d\n" % (r["end"] + 1))
    scr = os.path.join(out, "ares.txt")
    open(scr, "w").writelines(lines)
    env = dict(os.environ, ARES_REF_FIRMWARE=os.path.join(src, "mia", "Firmware", "Nintendo 64"))
    if pads_used(r) > 1:
        env["ARES_REF_PADS"] = str(pads_used(r))
    if sys.platform == "darwin":
        env["DYLD_LIBRARY_PATH"] = "/Applications/ares.app/Contents/Frameworks"
    if r["sram"]:
        env["ARES_REF_SRAM"] = os.path.abspath(r["sram"])
    if r["save"]:
        env["ARES_REF_FLASH"] = os.path.abspath(os.path.join(out, "ares.flash"))
        make_save(r["save"], env["ARES_REF_FLASH"], "n64")
    elif "ARES_REF_FLASH" not in env:
        # a blank (erased) flash chip, as the port's blank save: without ARES_REF_FLASH the cartridge has no flash chip,
        # so whatever the game saves during the route is gone the next time it reads the save (Mystery Gift forgot the
        # day's gift and gave a second one)
        env["ARES_REF_FLASH"] = os.path.abspath(os.path.join(out, "ares.flash"))
        with open(env["ARES_REF_FLASH"], "wb") as f:
            f.write(b"\xff" * 0x20000)
    if r["gb"]:
        env["ARES_REF_GBROM"] = os.environ.get("GB_ARES_ROM_" + r["gb"], os.environ["GB_ROM_" + r["gb"]])
        if r["gbsav"] in os.environ or r["gbsav"] != "GB_SAV_" + r["gb"]:
            env["ARES_REF_GBSAV"] = os.environ.get(r["gbsav"].replace("GB_SAV_", "GB_ARES_SAV_", 1), os.environ[r["gbsav"]])
        env.setdefault("ARES_REF_GBBOARD", gb_board(env["ARES_REF_GBROM"]))
    if r["gb2"]:
        # controller 2's Transfer Pak holds its own cartridge (tools/ares_ref/ares-multi-transfer-pak.patch)
        env["ARES_REF_GBROM2"] = os.environ.get("GB_ARES_ROM_" + r["gb2"], os.environ["GB_ROM_" + r["gb2"]])
        if r["gbsav2"] in os.environ or r["gbsav2"] != "GB_SAV_" + r["gb2"]:
            env["ARES_REF_GBSAV2"] = os.environ.get(r["gbsav2"].replace("GB_SAV_", "GB_ARES_SAV_", 1), os.environ[r["gbsav2"]])
        env.setdefault("ARES_REF_GBBOARD2", gb_board(env["ARES_REF_GBROM2"]))
        env["ARES_REF_PADS"] = str(max(2, int(env.get("ARES_REF_PADS", "1"))))
    if r["syncs"]:
        env["ARES_REF_SYNC_LOG"] = os.path.join(out, "ares_sync.txt")
    if r["rng"]:
        env["ARES_REF_XCHECK_RNG"] = r["rng"]
        env["ARES_REF_RETRACES"] = os.path.join(out, "ares_retraces.txt")
    if r["rng"] or any(r["moves"]) or any(r["species"]) or r["fixture"]:
        env["ARES_REF_XCHECK"] = os.path.join(out, "ares_rng.txt")
    if r["hit"]:
        env["ARES_REF_HIT"] = "1"
    if r["effect"]:
        env["ARES_REF_EFFECT"] = "1"
    for side, moves in enumerate(r["moves"]):
        if moves:
            env["ARES_REF_MOVES%d" % (side + 1)] = moves
    for side, species in enumerate(r["species"]):
        if species:
            env["ARES_REF_SPECIES%d" % (side + 1)] = species
    for key, value in r["fixture"].items():
        env["ARES_REF_" + key.upper()] = str(value)
    link = os.path.join(out, "rom.z64")  # nall rewrites path arguments with spaces
    if os.path.lexists(link):
        os.remove(link)
    os.symlink(os.path.abspath(os.environ["ROM"]), link)
    exe = os.path.join(build, "ares_ref.exe" if os.name == "nt" else "ares_ref")
    cache_frame, load_args = 0, []
    if os.environ.get('SCREEN_DIFF_ARES_BOOT_CACHE'):
        if r['sram'] or r['gb']:
            raise ValueError('reference boot cache cannot be used with SRAM or Transfer Pak fixtures')
        cache = runpy.run_path(os.path.join(HERE, 'boot_cache.py'))
        scr, load_args, cache_frame = cache['prepare'](lines, os.environ['SCREEN_DIFF_ARES_BOOT_CACHE'],
                                                     exe, os.environ['ROM'], out, r['rng'])
    error = None
    with open(os.path.join(out, "ares.log"), "w") as log:
        try:
            subprocess.run([exe, link, scr] + load_args, env=env, stdout=log, stderr=subprocess.STDOUT,
                           timeout=int(os.environ.get("SCREEN_DIFF_TIMEOUT", "3600")), check=True)
        except (subprocess.CalledProcessError, subprocess.TimeoutExpired, OSError) as exc:
            error = exc
    os.remove(link)
    if cache_frame:
        cache['restore'](out, cache_frame)
    # ~130 frames per checkpoint at 460 KB each as PPM: keep them as PNG (about a fifth of that)
    try:
        from PIL import Image
        for _, l in r["shots"]:
            d = os.path.join(adir, l)
            for f in os.listdir(d):
                if f.endswith(".ppm"):
                    Image.open(os.path.join(d, f)).save(os.path.join(d, f[:-4] + ".png"), compress_level=1)
                    os.remove(os.path.join(d, f))
    except ImportError:
        pass
    empty = [l for _, l in r["shots"] if not os.listdir(os.path.join(adir, l))]
    if empty:
        print("ares: no picture for", " ".join(empty))
    if error:
        raise error


def main():
    args = sys.argv[1:]
    if len(args) < 2:
        sys.exit(__doc__)
    route, out = args[0], os.path.abspath(args[1])
    flags = args[2:]
    emit = "--emit-rec" in flags
    if "ROM" not in os.environ and not emit:
        sys.exit("set ROM to the Pokemon Stadium 2 (USA) .z64")
    r = parse_route(route)
    if "--window" in flags:
        r["window"] = tuple(int(v) for v in flags[flags.index("--window") + 1].split(","))
        r["end"] = max([f for f, _ in r["shots"]] + [f + h for f, _, h in r["presses"]]) + r["ares_delay"] + r["window"][1] + 2
    extra = {}
    for i, f in enumerate(flags):
        if f == "--port-env":
            k, v = flags[i + 1].split("=", 1)
            extra[k] = v
    os.makedirs(out, exist_ok=True)
    if emit:
        # --emit-rec: writes <out>/port.rec (the input recording) and <out>/port.env (the env the port needs for it)
        # and stops; the game is not run, ares is not run, no pictures are taken
        run_port(r, out, extra, emit=True)
        print("%s: %d frames -> %s/port.rec, port.env" % (os.path.basename(route), r["end"], out))
        return
    with open(os.path.join(out, "route.txt"), "w") as f:
        f.write("route %s\nwindow %d %d\nboot_offset %d\n" % ((os.path.abspath(route),) + r["window"] + (r["boot_offset"],)))
        for fr, label in r["shots"]:
            f.write("shot %d %s\n" % (fr, label))
    failures = []
    sides = [("port", "--ares-only" not in flags, lambda: run_port(r, out, extra)),
             ("ares", "--port-only" not in flags, lambda: run_ares(r, out))]
    # @rng: ares first, so the port can replay the lag frames it recorded (ares_retraces.txt; a --port-only run uses
    # the one already in <out>)
    if r["rng"]:
        sides.reverse()
    for side, enabled, play in sides:
        if enabled:
            if side == "ares" and "--reuse-ares" in flags:
                print("ares: reusing this run directory's reference captures")
                continue
            try:
                play()
            except (subprocess.CalledProcessError, subprocess.TimeoutExpired, OSError) as exc:
                failures.append(side)
                print("%s failed: %s" % (side, exc), flush=True)
    sync = check_sync(out, len(r["syncs"])) if r["syncs"] else {}
    validation = {"sides": {}, "issues": [], "ares_reused": "--reuse-ares" in flags}
    for side, enabled in (("port", "--ares-only" not in flags), ("ares", "--port-only" not in flags)):
        if not enabled:
            continue
        labels = [label for _, label in r["shots"]]
        if side == "port":
            captured = sum(os.path.isfile(os.path.join(out, "port", label + ".ppm")) for label in labels)
        else:
            captured = sum(any(name.endswith((".ppm", ".png")) for name in os.listdir(os.path.join(out, "ares", label)))
                           if os.path.isdir(os.path.join(out, "ares", label)) else False for label in labels)
        validation["sides"][side] = dict(expected_captures=len(labels), captures=captured, sync=sync.get(side))
        if captured != len(labels):
            validation["issues"].append("%s captured %d/%d checkpoints" % (side, captured, len(labels)))
        if side in sync and sync[side]["recorded"] != len(r["syncs"]):
            validation["issues"].append("%s recorded %d/%d sync points" % (side, sync[side]["recorded"], len(r["syncs"])))
    if len(validation["sides"]) == 2 and sync:
        if sync["port"]["timeouts"] != sync["ares"]["timeouts"]:
            validation["issues"].append("port and ares timed out at different sync points")
    validation["complete"] = not failures and not validation["issues"]
    with open(os.path.join(out, "validation.json"), "w") as f:
        json.dump(validation, f, indent=2)
    for issue in validation["issues"]:
        print("incomplete comparison:", issue)
    if r["rng"]:
        check_rng(out)
        if os.path.exists(os.path.join(out, "port_phase.txt")) and os.path.exists(os.path.join(out, "ares_phase.txt")):
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # run_all.py starts us with -I
            import phase_diff
            phase_diff.report(os.path.join(out, "port_phase.txt"), os.path.join(out, "ares_phase.txt"))
    print("%s: %d checkpoints, %d frames -> %s" % (os.path.basename(route), len(r["shots"]), r["end"], out))
    if not validation["complete"]:
        sys.exit(1)


def check_sync(out, n):
    """How long each side waited at each sync point (a timeout: the event never came, so the two went apart)."""
    result = {}
    for side in ("port", "ares"):
        path = os.path.join(out, side + "_sync.txt")
        rows = []
        if os.path.exists(path):
            with open(path) as f:
                rows = [line.split() for line in f]
        waits = " ".join("%s:%s%s" % (r[2], r[5], "(timeout)" if "timeout" in r else "") for r in rows)
        timeouts = [int(r[1]) for r in rows if "timeout" in r]
        result[side] = dict(recorded=len(rows), reached=len(rows) - len(timeouts), timeouts=timeouts)
        print("%s sync points reached %d/%d, waited %s" % (side, result[side]["reached"], n, waits or "-"))
    return result


def check_rng(out):
    """Compares the random values both games drew (@rng): the same function, call and value in the same order, or
    the battles went apart (a function called a different number of times, e.g. one side's extra turn)."""
    def draws(name):
        path = os.path.join(out, name)
        if not os.path.exists(path):
            return None
        return [tuple(l.split()[1:5]) for l in open(path) if l.startswith("R ")]
    port, ares = draws("port_rng.txt"), draws("ares_rng.txt")
    if port is None or ares is None:
        return
    first = next((i for i, (a, b) in enumerate(zip(port, ares)) if a[0::3] != b[0::3] or a[1] != b[1]), None)
    if first is None and len(port) == len(ares):
        print("random numbers: the same %d draws on both sides" % len(port))
    elif first is None:
        print("random numbers: the first %d draws agree; port drew %d, ares %d" % (min(len(port), len(ares)), len(port), len(ares)))
    else:
        print("random numbers: draw %d differs (port %s, ares %s)" % (first, " ".join(port[first]), " ".join(ares[first])))


if __name__ == "__main__":
    main()
