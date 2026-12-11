#!/usr/bin/env python3
"""Player-bot driver (see README.md): runs the port with the PORT_BOT_* hook, asks a policy for the pads every frame,
and leaves the run's own recording (a plain .rec) behind.

  python3 tools/bot/bot.py --prefix pre.rec --policy scyther --out DIR [--bin build/diaulos] [--rom ROM]
         [--env KEY=VALUE ...] [--max-frames N] [--tail N] [--log-states]

--prefix   a recording (tools/screen_diff/run.py --emit-rec) that plays the menus up to the minigame; the bot takes over
           at its '# end' frame. Its port.env goes in as --env KEY=VALUE (PORT_XCHECK_RNG=...).
--policy   a policy in tools/bot/policies.py: a function state JSON -> pads (see there).
--out      DIR/bot.rec (the whole run as a recording), DIR/states.jsonl ((state, action) per frame: training data),
           DIR/port.log.
"""
import argparse, json, os, shutil, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "evidence"))
sys.path.insert(0, os.path.join(HERE, ".."))
sys.path.insert(0, HERE)
from evcommon import DEFAULT_BIN, default_rom, end_frame  # noqa: E402
from runner_platform import process_options, backend_home  # noqa: E402
import policies  # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--prefix", required=True)
    ap.add_argument("--policy", required=True, help="name in policies.POLICIES")
    ap.add_argument("--out", required=True)
    ap.add_argument("--bin", default=DEFAULT_BIN)
    ap.add_argument("--rom")
    ap.add_argument("--env", action="append", default=[])
    ap.add_argument("--max-frames", type=int, default=60000, help="stop the run this many frames after the prefix")
    ap.add_argument("--shots", help="comma-separated frames to capture (DIR/shots/*.png; the ppm files are converted and removed)")
    ap.add_argument("--log-states", action="store_true", help="log every frame (default: only frames with a button or a change)")
    a = ap.parse_args()

    out = os.path.abspath(a.out)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    rom = a.rom or default_rom()
    prefix = os.path.abspath(a.prefix)
    start = end_frame(prefix)
    if not start:
        sys.exit("%s has no '# end <frame>' line" % prefix)
    fifo_out, fifo_in = os.path.join(out, "bot_out"), os.path.join(out, "bot_in")
    os.mkfifo(fifo_out)
    os.mkfifo(fifo_in)
    env = dict(os.environ)
    for k in list(env):
        if k.startswith(("PORT_EVID", "PORT_STOP", "PORT_REPLAY", "PORT_QUIT", "PORT_BOT")):
            del env[k]
    backend_home(env, os.path.join(out, "home"))
    env.update(PORT_REPLAY=prefix, PORT_SPEED="max", PORT_HIDDEN_WINDOW="1", PORT_GB_RTC="0", SDL_AUDIO_DRIVER="dummy",
               PORT_FLASH_FILE=os.path.join(out, "save.flash"), PORT_SRAM_FILE=os.path.join(out, "save.sra"),
               PORT_RECORD=os.path.join(out, "bot.rec"), PORT_BOT_OUT=fifo_out, PORT_BOT_IN=fifo_in,
               PORT_BOT_FROM=str(start + 1), PORT_SCREENSHOT_NOSTOP="1")
    for kv in a.env:
        k, v = kv.split("=", 1)
        env[k] = v
    if a.shots:
        shots = os.path.join(out, "shots")
        os.makedirs(shots)
        env.update(PORT_SCREENSHOT_DIR=shots, PORT_SHOT_AT=a.shots, PORT_SCREENSHOT_STOP_ONLY="1", PORT_SCREENSHOT_MAX_MB="1",
                   PORT_SHOT_SCALE="2")
    policy = policies.POLICIES[a.policy]()
    log = open(os.path.join(out, "port.log"), "w")
    proc = subprocess.Popen([os.path.abspath(a.bin), rom], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT,
                            **process_options())
    fout = open(fifo_out, "r")   # the port opens OUT for writing first, then IN for reading
    fin = open(fifo_in, "w")
    states = open(os.path.join(out, "states.jsonl"), "w")
    last_pads, frames, t0 = None, 0, time.time()
    try:
        for line in fout:
            state = json.loads(line)
            action = policy(state)
            pads = action.get("pads", {})
            for port, (buttons, sx, sy) in sorted(pads.items()):
                fin.write("pad %d %d %d %d\n" % (port, buttons, sx, sy))
            stop = action.get("stop") or state["frame"] >= start + a.max_frames
            if stop:
                fin.write("stop\n")
            fin.write("ok\n")
            fin.flush()
            frames += 1
            if a.log_states or pads != last_pads or action.get("note"):
                states.write(json.dumps({"state": state, "action": {"pads": {str(k): v for k, v in pads.items()},
                                                                  "note": action.get("note")}}) + "\n")
            last_pads = pads
            if stop:
                break
    finally:
        states.close()
        try:
            fin.close()
        except BrokenPipeError:
            pass
        try:
            proc.wait(timeout=120)
        except subprocess.TimeoutExpired:
            proc.kill()
    if a.shots:   # small pngs (macOS sips), no ppm left behind
        for fn in os.listdir(shots):
            if fn.endswith(".ppm"):
                path = os.path.join(shots, fn)
                if (fn.startswith("stop_") or os.environ.get("BOT_KEEP_SHOTS")) and shutil.which("sips"):
                    subprocess.run(["sips", "-Z", "480", "-s", "format", "png", path, "--out", path[:-4] + ".png"],
                                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                os.remove(path)
    print("bot: %d frames after frame %d in %.0f s, exit %s; recording %s" % (frames, start, time.time() - t0,
                                                                                proc.returncode, os.path.join(out, "bot.rec")))


if __name__ == "__main__":
    main()
