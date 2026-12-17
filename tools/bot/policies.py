"""Rule policies for the player bot (tools/bot/README.md).

A policy factory returns a function  state -> action  where
  state  = {"frame": N, "v": {"D_8650C5E4": 12, "D_8650C45C": [0,0,0,0], ...}}   (src/port/bot_state.c)
  action = {"pads": {1: (buttons, stick_x, stick_y)}, "stop": False, "note": "why"}
The function may keep memory in its closure. It must depend on nothing but the state, so a learned model (one that picks
one of N legal moves from a JSON state) can stand in for it: LEGAL_BUTTONS lists the single-press moves.
"""

A, B, START = 0x8000, 0x4000, 0x1000
LEGAL_BUTTONS = [0, A, B, START, 0x0800, 0x0400, 0x0200, 0x0100]  # none, A, B, START, D-pad up/down/left/right


def tap(frame, button=A, period=30, down=6):
    """a press of `button` for `down` frames out of every `period`"""
    return button if frame % period < down else 0


def scyther():
    """Clear Cut Challenge (fragment 53): cut a log with A on the frame the game calls perfect.
    The cut handler (fragment53_code.c func_86503178) scores diff = D_8650C4DC - D_8650C5E4 + D_8650D9D4 and gives the
    most points for diff == 0; D_8650C5E4 counts the falling log's frames. A press during frame t is read by the game
    during that frame, so press when the counter is `lead` frames short of the perfect one. Outside the cut phase the
    policy taps START and A in turn to move the screens on (instructions, results)."""
    lead = 1  # the game reads the press one counter step after the retrace that latched it
    pressed_for = [0]

    def policy(state):
        v, f = state["v"], state["frame"]
        active = v["D_8650C5EC"] == 1 and v["D_8650C5E8"] != -2 and v["D_8650C610"] == 0
        if active and v["D_8650C494"] != 1:
            perfect = v["D_8650C4DC"] + v["D_8650D9D4"]
            if v["D_8650C5E4"] == perfect - lead:
                pressed_for[0] = 3
            if pressed_for[0]:
                pressed_for[0] -= 1
                return {"pads": {1: (A, 0, 0)}, "note": "cut at counter %d" % v["D_8650C5E4"]}
            return {"pads": {}}
        return {"pads": {1: (tap(f, START if (f // 60) % 2 else A), 0, 0)}}

    return policy


def idle():
    """no input (a baseline: the minigame plays out with a human that does nothing)"""
    return lambda state: {"pads": {}}


def mash4():
    """four human players that tap A and START in turn (screens move on, games are not played)"""
    def policy(state):
        f = state["frame"]
        b = tap(f, START if (f // 60) % 2 else A)
        return {"pads": {p: (b, 0, 0) for p in (1, 2, 3, 4)}}
    return policy


GAME_FRAGMENTS = {"fragment49": 0, "fragment47": 1, "fragment53": 2, "fragment50": 3, "fragment51": 4, "fragment54": 5,
                  "fragment52": 6, "fragment59": 7, "fragment55": 8, "fragment60": 9, "fragment56": 10, "fragment61": 11,
                  "fragment45": 12}   # the Mini-Game Park games by fragment (12 = the Quiz bonus); the select screen is 63
GAME_NAMES = ["golbat", "hitmontop", "scyther", "furret", "mrmime", "pichu", "donphan", "cleffa", "togepi", "delibird",
              "chansey", "eevee", "quiz"]


GAME_PREFERENCE = [2, 4, 3, 11]   # the games a bot can finish, best first (set by the policy)
DPAD = [0x800, 0x400, 0x200, 0x100]   # up, down, left, right: the game picker's neighbour table order (D_87E19B7C)


def pick_move(nav, src, dst):
    """first D-pad move on a shortest path from game src to game dst in the picker's neighbour table (None if no path)"""
    if src == dst:
        return None
    prev, queue = {src: None}, [src]
    for g in queue:
        for k in range(4):
            n = nav[g * 4 + k]
            if 0 <= n < 12 and n not in prev:
                prev[n] = (g, k)
                queue.append(n)
    if dst not in prev:
        return None
    node = dst
    while prev[node][0] != src:
        node = prev[node][0]
    return prev[node][1]


def select_pads(v, f, prefer=None):
    """What the four human players press on the Mini-Game Champion's select screen (fragment 63): A taps through the
    round intro, the die, the results and the podium; the game roulette (mode 0) is only waited out; when the die gives a
    player the choice (mode 1) the chooser's D-pad walks the picker to the first game of `prefer` not played yet, then A.
    The state numbers are MinigameSelectMain.state (fragment63_30B540.c): 1 round intro and die, 2 game picker, 3 results,
    4 podium in, 5 prize message, 6 prize to the cartridge, 7 wait for A, 8/9 fade out."""
    state = v.get("SEL_state", 0)
    if state in (1, 3, 5, 6, 7):
        b = tap(f, A, 24, 6)
        return {p: (b, 0, 0) for p in (1, 2, 3, 4)}
    if state == 2:
        menu = v.get("SEL_menu", [0] * 7)
        if menu[3] == 1 and menu[0] == 1:   # a player chooses the game
            port = menu[4] + 1
            played = v.get("MG_played", 0)
            wanted = [g for g in (prefer or GAME_PREFERENCE) if not played >> g & 1] or list(prefer or GAME_PREFERENCE)
            for g in wanted:
                move = pick_move(v["SEL_nav"], menu[1], g)
                if g == menu[1]:
                    return {port: (tap(f, A, 24, 6), 0, 0)}
                if move is not None:
                    return {port: (DPAD[move] if f % 20 < 4 else 0, 0, 0)}
    return {}


def pattern_pad(name, f, age=0):
    """one generic input for port 1, a function of the frame (to find what a game rewards)"""
    phase = (f // 45) % 4
    sticks = [(70, 0), (0, 70), (-70, 0), (0, -70)]
    sx, sy = sticks[phase]
    if name == "mashA":
        return (tap(f, A, 4, 2), 0, 0)
    if name == "mashB":
        return (tap(f, B, 4, 2), 0, 0)
    if name == "holdA":
        return (A, 0, 0)
    if name == "sweepA":
        return (tap(f, A, 4, 2), sx, sy)
    if name == "sweep":
        return (0, sx, sy)
    if name.startswith("hold"):   # holdL holdR holdU holdD: stick held, A mashed
        d = {"L": (-70, 0), "R": (70, 0), "U": (0, 70), "D": (0, -70)}[name[4]]
        return (tap(f, A, 4, 2), d[0], d[1])
    if name == "idle":
        return (0, 0, 0)
    if name == "idleA":   # nothing but a slow A tap (results screens)
        return (tap(f, A, 60, 6), 0, 0)
    if name == "cycle":   # a new pattern every 240 frames
        return pattern_pad(CYCLE[(age // 240) % len(CYCLE)], f)
    raise KeyError(name)


def champion(game_policies, scan=False, pattern=None, stop_round=False, stuck_after=9000, win_state=5, quiz=None, prize_code=False):
    """stuck_after: stop (note "stuck:<game>") when one game has run this many frames; win_state: stop 700 frames after
    the select screen reaches this state (5 = the prize message, a human won the Champion)."""
    seen = [False]
    won = [0]
    sel_shift = int(os.environ.get("BOT_SELSHIFT", "0"))   # frames added to the select screen's tap clock (changes when the die is thrown)
    sel = [None, 0]   # (select state, substate, die) and the frame it last changed at
    """Mini-Game Champion with four human players: the select screen above, and per game the policy in game_policies
    (name -> function (state, frames since the game's fragment loaded) -> {port: pad}); a game without one is idled
    through with START/A taps. scan: stop as soon as the first game's fragment loads (to see which game a seed rolls)."""
    def policy(state):
        v, f = state["v"], state["frame"]
        frag = v.get("FRAG")
        if frag == "fragment63":
            key = (v.get("SEL_state"), v.get("SEL_sub"), tuple(v.get("SEL_menu", ())))
            if key != sel[0]:
                sel[0], sel[1] = key, f
            elif f - sel[1] > 3000 and v.get("SEL_state") not in (3, 5, 7, 9):
                return {"pads": {}, "stop": True, "note": "stuck:select %s" % (key,)}
            if win_state and v.get("SEL_state") == win_state:
                won[0] = won[0] or f
                if f - won[0] > 700:
                    return {"pads": {}, "stop": True, "note": "champion %s" % v["MG_tokens"]}
            if stop_round and seen[0] and v.get("SEL_state") == 3 and v.get("SEL_frames", 0) > 200:
                return {"pads": {}, "stop": True, "note": "round over, tokens %s" % v["MG_tokens"]}
            if prize_code and v.get("SEL_state") == 5 and v.get("SEL_frames", 0) < 30 + 8 * len(PRIZE_CODE):
                # the prize message: the 30-press code of func_87E07CD0 (fragment63) on 1P before anything else
                age = v.get("SEL_frames", 0) - 30
                if age < 0:
                    return {"pads": {}}
                return {"pads": {1: (PRIZE_CODE[age // 8] if age % 8 < 3 else 0, 0, 0)}}
            return {"pads": select_pads(v, f + sel_shift)}
        seen[0] = True
        if frag == "fragment45" and quiz:
            return {"pads": quiz(v, f - v.get("FRAG_TICK", 0), f)}
        if frag == "fragment45":
            # the Pokémon Quiz (a draw's tiebreak): the right answer's C button on 1P (QZ_answer, fragment45), tapped
            c = [0x8, 0x1, 0x4, 0x2][v["QZ_answer"] & 3]
            return {"pads": {1: (c if f % 30 < 4 else 0, 0, 0)}}
        game = GAME_NAMES[GAME_FRAGMENTS[frag]] if frag in GAME_FRAGMENTS else None
        if game and game != "quiz" and f - v.get("FRAG_TICK", 0) > stuck_after:
            return {"pads": {}, "stop": True, "note": "stuck:%s" % game}
        if scan:
            return {"pads": {}, "stop": game is not None, "note": "game %s" % game}
        fn = game_policies.get(game)
        age = f - v.get("FRAG_TICK", 0)
        if fn:
            return {"pads": fn(v, age, f)}
        if pattern:
            # instructions: START taps (once the screen is up); the game: the pattern. START taps at ages 400-1000
            if age in range(450, 456):
                return {"pads": {1: (START, 0, 0)}}
            if age < 460:
                return {"pads": {}}
            return {"pads": {1: pattern_pad(pattern, f, age - 460)}}
        return {"pads": {p: (tap(f, START if (f // 90) % 2 else A, 30, 6), 0, 0) for p in (1,)}}
    return policy


import os


def _park_screens(f):
    """START/A taps for the instructions, the countdown and the results (one pad)"""
    return {"pads": {1: (tap(f, START if (f // 60) % 2 else A), 0, 0)}}


LAMP_DPAD = {1: 0x800, 2: 0x400, 3: 0x100, 4: 0x200}   # Pichu: the lamp's direction (record +8) -> the D-pad bit


def pichu():
    """Pichu's Power Plant (fragment 54): a lamp lights (P_lamp[k], k = 1 up, 2 down, 3 right, 4 left; 5 = press A with
    the direction, 6 = B); the player who presses the direction and the matching button scores power (P_power). The press
    is held 3 frames when the lamp appears, then released (the game latches one press per press: P_latch)."""
    seen = {"sig": None, "left": 0}

    def policy(state):
        v, f = state["v"], state["frame"]
        if v.get("FRAG") == "fragment54" and v.get("P_mode") == 7:   # the results menu after a game: stop here
            seen["end"] = seen.get("end") or f
            if f - seen["end"] > 150:
                return {"pads": {}, "stop": True, "note": "won: power %s" % v["P_power"]}
        if v.get("FRAG") != "fragment54" or v.get("P_mode") != 1:
            seen["sig"], seen["left"] = None, 0
            return _park_screens(f)
        lit = [k for k in range(1, 5) if v["P_lamp"][k]]
        if lit:
            k = lit[0]
            if f % 4 < 2:   # a press scores a point each time the latch is released in between
                b = LAMP_DPAD[k] | (A if v["P_lamp"][k] == 5 else B)
                return {"pads": {1: (b, 0, 0)}, "note": "lamp %d/%d" % (k, v["P_lamp"][k])}
        return {"pads": {}}
    return policy


def togepi():
    """Tumbling Togepi (fragment 55): the D-pad down runs forward, left/right steer (fragment55_code.c func_867043AC)"""
    seen = {}

    def policy(state):
        v, f = state["v"], state["frame"]
        if v.get("FRAG") == "fragment55" and v.get("T_mode") == 7:   # the results menu: stop
            seen["end"] = seen.get("end") or f
            if f - seen["end"] > 150:
                return {"pads": {}, "stop": True, "note": "finished: winner %s progress %s" % (v["T_winner"], v["T_prog100"])}
        if v.get("FRAG") != "fragment55" or v.get("T_mode") != 1:
            return _park_screens(f)
        weave = int(os.environ.get("BOT_WEAVE", "0"))   # frames per side (0: straight down the middle)
        side = 0 if not weave else (0x200 if (f // weave) % 2 else 0x100)
        return {"pads": {1: (0x400 | side, 0, 0)}}
    return policy


def script():
    """a fixed input script (to look at what the game does): BOT_SCRIPT="age:buttons:frames,..." (age = frames after the
    takeover, buttons in decimal or 0x hex), e.g. "100:0x1000:6,200:0x400:6"; stops BOT_SCRIPT_END frames after the takeover"""
    steps = [tuple(int(x, 0) for x in item.split(":")) for item in os.environ.get("BOT_SCRIPT", "").split(",") if item]
    end = int(os.environ.get("BOT_SCRIPT_END", "3000"))
    first = [None]

    def policy(state):
        f = state["frame"]
        first[0] = first[0] or f
        age = f - first[0]
        if age >= end:
            return {"pads": {}, "stop": True, "note": "script end"}
        for t, b, n in steps:
            if t <= age < t + n:
                return {"pads": {1: (b, 0, 0)}, "note": "script %#x" % b}
        return {"pads": {}}
    return policy


L, R = 0x20, 0x10
# the button codes the prize message of the Champion's podium listens for (fragment63 func_87E07CD0, 30 presses read
# from D_87E1A180 / D_87E1A1BC: both tables hold R R R R L L L L L L L R L L L L L L L L L R R R R R R R L L, so the one
# entry completes both codes at once: func_87E07CB0 and func_87E07C90, which set the two unlock bits)
PRIZE_CODE = [R] * 4 + [L] * 7 + [R] + [L] * 9 + [R] * 7 + [L] * 2
QZ_C = [0x8, 0x1, 0x4, 0x2]   # the C button of answer 0..3 (C-up, C-right, C-down, C-left)


def _quiz_pads(answer, f):
    """the Pokemon Quiz (fragment 45, also Earl's Academy tests and the Park quiz): the C button `answer` is tapped at
    the start of every 60-frame period, A in the middle of it (rules pages, 'next' screens, results)"""
    if f % 60 < 6:
        return {1: (QZ_C[answer & 3], 0, 0)}
    if 30 <= f % 60 < 36:
        return {1: (A, 0, 0)}
    return {}


def qz_right():
    """every quiz question answered right: the C button of QZ_answer (D_8AB1269A, the right answer 0 C-up, 1 C-right,
    2 C-down, 3 C-left), A in between (replays academy_quiz_perfect, ten of ten; the run ends by --max-frames)"""
    return lambda state: {"pads": _quiz_pads(state["v"]["QZ_answer"], state["frame"])}


def qz_wrong():
    """every quiz question answered wrong: the C button after the right one (QZ_answer + 1); the clock runs out with
    ten wrong answers (replay quiz_1p_level_back)"""
    return lambda state: {"pads": _quiz_pads(state["v"]["QZ_answer"] + 1, state["frame"])}


def champ_slowquiz(wait=1350):
    """Mini-Game Champion like champion_v1, but the first tiebreak Pokemon Quiz question gets no answer until `wait` frames
    after the quiz fragment loaded (it times out: nobody right, next question); then and in every later quiz 1P answers
    right (replay minigame_champion_quiz_timeout). Stops when a game does not end (stuck:pichu)"""
    first = {"tick": None}

    def quiz(v, age, f):
        tick = v.get("FRAG_TICK", 0)
        if first["tick"] is None:
            first["tick"] = tick
        if tick == first["tick"] and age < wait:
            return {}
        return {1: (QZ_C[v["QZ_answer"] & 3] if f % 30 < 4 else 0, 0, 0)}
    return champion({"scyther": _scyther_game()}, pattern="idleA", quiz=quiz)


def champ_prize():
    """champion_v1 with a long run (the default 7 tokens) whose winner is 1P: on the prize message 1P enters the button
    code (PRIZE_CODE) before the A taps; the replays that use it differ by the Transfer Pak (replays minigame_champion_pak_*)"""
    return champion({"scyther": _scyther_game()}, pattern="idleA", prize_code=True)


POLICIES = {"champ_prize": champ_prize, "qz_right": qz_right, "qz_wrong": qz_wrong, "champ_slowquiz": champ_slowquiz, "script": script, "pichu": pichu, "togepi": togepi, "scyther": scyther, "idle": idle, "mash4": mash4, "champion_scan": lambda: champion({}, scan=True),
            "champion_pattern": lambda: champion({}, pattern=os.environ.get("BOT_PATTERN", "mashA"), stop_round=True),
            "champion_idleA": lambda: champion({}, pattern="idleA"),
            "champion_probe": lambda: champion_probe(int(os.environ["BOT_GAME"]), os.environ.get("BOT_PATTERN", "idleA")),
            "champion_v1": lambda: champion(_v1_games(), pattern="idleA")}


def _v1_games():
    """champion_v1's game policies: Clear Cut Challenge; with BOT_PLAYALL=1 1P also plays Pichu's Power Plant and Tumbling
    Togepi (idle never ends them), the other players idle (1P wins them on points)"""
    games = {"scyther": _scyther_game()}
    if os.environ.get("BOT_PLAYALL") == "1":
        for name, make in (("pichu", pichu), ("togepi", togepi)):
            games[name] = (lambda pol: lambda v, age, f: {1: x for p, x in pol({"frame": f, "v": v}).get("pads", {}).items() if p == 1})(make())
    return games


def champion_probe(game, pattern):
    """round 1 only, the roller picks `game` (seeds whose first die gives the choice): idle / the pattern through it; stops
    when the select screen shows the round's results (note "round over, tokens") or the game does not end (stuck:)"""
    global GAME_PREFERENCE
    GAME_PREFERENCE = [game]
    return champion({"scyther": _scyther_game()}, pattern=pattern, stop_round=True)


def _scyther_game(offsets=None):
    """Clear Cut Challenge inside the Champion (four human players): every player cuts each log, 1P on the perfect frame
    and the others 6 counter steps early (the game waits for all four humans; 1P wins on points). Other screens: taps."""
    pressed = {1: 0, 2: 0, 3: 0, 4: 0}
    offsets = offsets or {1: 1, 2: 7, 3: 7, 4: 7}   # the press happens when the counter is `offset` short of the perfect one

    def game(v, age, f):
        active = v["D_8650C5EC"] == 1 and v["D_8650C5E8"] != -2 and v["D_8650C610"] == 0
        if active and v["D_8650C494"] != 1:
            perfect = v["D_8650C4DC"] + v["D_8650D9D4"]
            pads = {}
            for port in (1, 2, 3, 4):
                if v["D_8650C5E4"] == perfect - offsets[port]:
                    pressed[port] = 3
                if pressed[port]:
                    pressed[port] -= 1
                    pads[port] = (A, 0, 0)
            return pads
        b = tap(f, START if (f // 60) % 2 else A)
        return {port: (b, 0, 0) for port in (1, 2, 3, 4)}
    return game


def champ_tie():
    """Mini-Game Champion (four human ports) steered toward the die's tie rules (fragment63 round results, func_87E088E0):
    the die face's rule byte (MG_round[2], session 0x218E) is 1 or 2 only on the faces of the later die tables
    (D_87E1A308/31C/330, picked by how far the leader is ahead), and what happens then depends on whether the leader
    (best score) also won the round. Env: BOT_SHIFT  frames added to the select screen's tap clock (changes when the die
    is thrown, hence its face); BOT_QZ  comma list of the ports that answer each tiebreak quiz right in turn (default 1;
    a round decided by the Pokemon Quiz is won by that port, so "1,2" lets 2P win round 2 over a leader 1P);
    BOT_WANT  comma list of rule:next pairs that end the run (SEL_next is MinigameSelectMain.nextMode: 2 leader loses
    marks, 3 the rest gain, 0 the tie roulette); the run goes on 1200 frames past the first match. BOT_LOSE  comma
    list of rounds (1 = the first game) in which 1P does not win Clear Cut Challenge (every player cuts equally early:
    a draw, which the Pokemon Quiz decides for the BOT_QZ port); BOT_DYN  comma list of die rules (MG_round[2]) whose
    round is played like that, decided when the game loads;
    BOT_WIN  comma list of round:port pairs (1 = the first game): in that round the port makes the perfect cut and the
    others (1P too) cut early, so the port wins the game itself (the winners get the selected flag; PR fix/minigame-winner-flag);
    BOT_PREFER  the game the roller picks when a face gives the choice (default 2, Clear Cut Challenge: the one game
    whose winner the bot decides by points, whoever has played it before)."""
    shift = int(os.environ.get("BOT_SHIFT", "0"))
    qz = [int(x) for x in os.environ.get("BOT_QZ", "1").split(",")]
    want = {tuple(int(y) for y in x.split(":")) for x in os.environ.get("BOT_WANT", "1:2,1:0,2:2,2:3").split(",")}
    global GAME_PREFERENCE
    GAME_PREFERENCE = [int(x) for x in os.environ.get("BOT_PREFER", "2").split(",")]
    lose = {int(x) for x in os.environ.get("BOT_LOSE", "").split(",") if x}
    dyn = {int(x) for x in os.environ.get("BOT_DYN", "").split(",") if x}
    swapped = {}   # game FRAG_TICK -> 2P takes 1P's part
    winners = {}   # game FRAG_TICK -> the port that wins Clear Cut (BOT_WIN round:port list, 1 = the first game)
    win_map = dict((int(x.split(":")[0]), int(x.split(":")[1])) for x in os.environ.get("BOT_WIN", "").split(",") if x)
    quiz_ticks = []
    games = []   # the FRAG_TICK of each game fragment loaded, in order: the round number
    seen = {"round": None, "hit": None}

    def quiz(v, age, f):
        tick = v.get("FRAG_TICK", 0)
        if tick not in quiz_ticks:
            quiz_ticks.append(tick)
        port = qz[(len(quiz_ticks) - 1) % len(qz)]
        return {port: (QZ_C[v["QZ_answer"] & 3] if f % 30 < 4 else 0, 0, 0)}

    win_game, draw_game = _scyther_game(), _scyther_game({1: 7, 2: 7, 3: 7, 4: 7})

    win_games = {}

    def scyther_round(v, age, f):
        tick = v.get("FRAG_TICK", 0)
        if tick in winners:   # another port makes the perfect cut: the others cut early (1P included)
            port = winners[tick]
            if port not in win_games:
                win_games[port] = _scyther_game(dict((p, 1 if p == port else 7) for p in (1, 2, 3, 4)))
            return win_games[port](v, age, f)
        return (draw_game if swapped.get(tick) else win_game)(v, age, f)

    inner = champion({"scyther": scyther_round}, pattern="idleA", quiz=quiz)

    def policy(state):
        v, f = state["v"], state["frame"]
        s = state
        note = None
        if v.get("FRAG") == "fragment63":
            s = {"frame": f + shift, "v": v}
            if v.get("SEL_state") == 3 and v.get("SEL_mode") == 4:
                key = (len(quiz_ticks), tuple(v["MG_tokens"]), v["MG_round"][2], v["SEL_next"])
                if seen["round"] != key:
                    seen["round"] = key
                    note = "results rule %d next %d tokens %s coins %d" % (v["MG_round"][2], v["SEL_next"], v["MG_tokens"], v["MG_round"][1])
                    if seen["hit"] is None and (v["MG_round"][2], v["SEL_next"]) in want:
                        seen["hit"] = f
        frag = v.get("FRAG")
        if frag in GAME_FRAGMENTS and frag != "fragment45":
            tick = v.get("FRAG_TICK", 0)
            if tick not in games:
                games.append(tick)
                swapped[tick] = len(games) in lose or v["MG_round"][2] in dyn
                if len(games) in win_map:
                    winners[tick] = win_map[len(games)]
        action = inner(s)
        if note:
            action = dict(action, note=note)
        if seen["hit"] is not None and f - seen["hit"] > 1200:
            return {"pads": {}, "stop": True, "note": "tie rule reached"}
        return action
    return policy


POLICIES["champ_tie"] = champ_tie


def champ_one():
    """Mini-Game Champion with ONE human (PORT_PADS=1, three COMs; prefix: the Park's 1P Champion menu, COM level and token
    goal picked). Like champ_tie but only port 1 plays: 1P cuts Clear Cut Challenge on the perfect frame (wins the round
    over the COMs) except in the rounds of BOT_LOSE (comma list, 1 = the first game) where 1P cuts BOT_LOSEOFF (default 7)
    counter steps early (a COM wins or the COMs draw). Env: BOT_SHIFT, BOT_WANT (rule:next pairs, see champ_tie), BOT_PREFER
    as in champ_tie; BOT_NOSTOP=1 does not stop on a match (plays on to the podium); BOT_PLAYALL=1 also plays Pichu and Togepi (idle never ends there); BOT_SHIFTS a per-round list of BOT_SHIFT (entry n is used for the die before game n+1), BOT_STOPGAME=n stops when game n loads (note: its name). Notes: results rule R next N."""
    shift = int(os.environ.get("BOT_SHIFT", "0"))
    shifts = [int(x) for x in os.environ.get("BOT_SHIFTS", "").split(",") if x]   # per round: the select clock's shift before game n+1
    stopgame = int(os.environ.get("BOT_STOPGAME", "0"))   # stop when this game (1 = the first) loads, noting its name
    want = {tuple(int(y) for y in x.split(":")) for x in os.environ.get("BOT_WANT", "1:0").split(",") if x}
    global GAME_PREFERENCE
    GAME_PREFERENCE = [int(x) for x in os.environ.get("BOT_PREFER", "2").split(",")]
    lose = {int(x) for x in os.environ.get("BOT_LOSE", "").split(",") if x}
    loseoff = int(os.environ.get("BOT_LOSEOFF", "7"))
    nostop = os.environ.get("BOT_NOSTOP") == "1"
    games, swapped = [], {}
    quiz_ticks = []
    seen = {"round": None, "hit": None}
    win_game, lose_game = _scyther_game(), _scyther_game({1: loseoff, 2: 7, 3: 7, 4: 7})

    def scyther_round(v, age, f):
        g = lose_game if swapped.get(v.get("FRAG_TICK", 0)) else win_game
        return {p: x for p, x in g(v, age, f).items() if p == 1}

    def quiz(v, age, f):
        return {1: (QZ_C[v["QZ_answer"] & 3] if f % 30 < 4 else 0, 0, 0)}

    def as_game(make):   # a Park policy (state -> action) as a Champion game policy: 1P plays, the stop is dropped
        pol = make()
        return lambda v, age, f: {1: x for p, x in pol({"frame": f, "v": v}).get("pads", {}).items() if p == 1}

    games_play = {"scyther": scyther_round}
    if os.environ.get("BOT_PLAYALL") == "1":   # Pichu's Power Plant and Tumbling Togepi need real input (idle never ends)
        games_play.update(pichu=as_game(pichu), togepi=as_game(togepi))
    inner = champion(games_play, pattern="idleA", quiz=quiz)

    def policy(state):
        v, f = state["v"], state["frame"]
        s, note = state, None
        if v.get("FRAG") == "fragment63":
            s = {"frame": f + (shifts[len(games)] if len(games) < len(shifts) else shift), "v": v}
            if v.get("SEL_state") == 0:
                return {"pads": {1: (tap(f, A, 24, 6), 0, 0)}}
            if v.get("SEL_state") == 3 and v.get("SEL_mode") == 4:
                key = (len(games), tuple(v["MG_tokens"]), v["MG_round"][2], v["SEL_next"])
                if seen["round"] != key:
                    seen["round"] = key
                    note = "results rule %d next %d tokens %s coins %d flags %s" % (v["MG_round"][2], v["SEL_next"], v["MG_tokens"], v["MG_round"][1], v["SEL_menu"][6])
                    if seen["hit"] is None and (v["MG_round"][2], v["SEL_next"]) in want:
                        seen["hit"] = f
        frag = v.get("FRAG")
        if frag in GAME_FRAGMENTS and frag != "fragment45":
            tick = v.get("FRAG_TICK", 0)
            if tick not in games:
                games.append(tick)
                swapped[tick] = len(games) in lose
                if stopgame and len(games) == stopgame:
                    return {"pads": {}, "stop": True, "note": "game %d is %s die rule %d coins %d tokens %s" % (
                        stopgame, GAME_NAMES[GAME_FRAGMENTS[frag]], v["MG_round"][2], v["MG_round"][1], v["MG_tokens"])}
        action = inner(s)
        action = dict(action, pads={p: x for p, x in action.get("pads", {}).items() if p == 1})
        if note:
            action["note"] = note
        if not nostop and seen["hit"] is not None and f - seen["hit"] > 1200:
            return {"pads": {}, "stop": True, "note": "tie rule reached"}
        return action
    return policy


POLICIES["champ_one"] = champ_one
