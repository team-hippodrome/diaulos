"""Per-replay time limits for the replay runners (run_replays.py, evidence/run_all.py, select_replays.py).

A run without pictures (PORT_NO_RENDER=1) has no freeze check: a replay that hangs only ends at its time limit. A fixed
limit long enough for the slowest replay (15 minutes) then costs that much for every hang, so each replay gets its own:

  - FACTOR x the seconds the replay took in the last pipeline (tools/select_replays.py index: its index.json, read
    from $REPLAY_SELECT_INDEX or <scratch>/replay-coverage/select/index.json), at least MIN_SECONDS;
  - but never more than BASE_SECONDS + frames / FLOOR_FPS, which is also the limit of a replay the index does not know.
    The slowest drawing-off runs of a full pipeline (battles, thirteen games at once) reach about 42 frames/s, so
    FLOOR_FPS leaves about 3x room; the cap matters because pipeline times taken with pictures and many runs at once
    were up to 26x a run on its own.

The limit is only meant to cut a hang short. PORT_REPLAY_TIMEOUT=<seconds> in the environment still raises every
limit to at least that (a slow machine, a debugger).
"""
import json
import os

FACTOR = 3.0
MIN_SECONDS = 90.0
BASE_SECONDS = 60.0
FLOOR_FPS = 15.0  # (pipeline 11: 50 cut off 16 battles that were only slow)

_cache = {}


def default_index():
    if os.environ.get("REPLAY_SELECT_INDEX"):
        return os.environ["REPLAY_SELECT_INDEX"]
    d = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))  # (the checkout; a worktree sits deeper)
    for _ in range(6):
        c = os.path.join(d, "scratch", "replay-coverage", "select", "index.json")
        if os.path.exists(c):
            return c
        d = os.path.dirname(d)
    return None


def known_seconds(index=None):
    """name -> seconds of the last pipeline run ({} without an index)"""
    path = index or default_index()
    if not path:
        return {}
    if path not in _cache:
        try:
            replays = json.load(open(path)).get("replays", {})
            _cache[path] = {n: float(r["seconds"]) for n, r in replays.items()
                            if r.get("seconds") and r.get("status") == "ok"}
        except (OSError, ValueError, KeyError, AttributeError):
            _cache[path] = {}
    return _cache[path]


def timeout_for(name, frames, index=None):
    cap = BASE_SECONDS + (frames or 0) / FLOOR_FPS
    secs = known_seconds(index).get(name)
    limit = min(cap, max(MIN_SECONDS, FACTOR * secs)) if secs else cap
    return max(limit, float(os.environ.get("PORT_REPLAY_TIMEOUT", "0") or 0))
