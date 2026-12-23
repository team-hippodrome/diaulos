"""Hercules beetle (Dynastes hercules): every segment is a rigid shell; walks three legs at a time and flies."""
import sys

from kit import *

SHELL, DARK, WING, TOOTH = range(4)


def rig_():
    r = Rig()
    r.add("root", None, (0, 0, 0))
    r.add("body", "root", (0, 0.235, 0))
    r.add("abdomen", "body", (0, 0.235, -0.06))
    r.add("thorax", "body", (0, 0.255, 0.075))
    r.add("head", "thorax", (0, 0.215, 0.300))
    for s, x in (("L", 1), ("R", -1)):
        r.add("feeler" + s, "head", (0.050 * x, 0.205, 0.345))
        r.add("fan" + s, "feeler" + s, (0.105 * x, 0.225, 0.385))
        r.add("cover" + s, "body", (0.045 * x, 0.360, 0.030))
        r.add("wing" + s, "body", (0.095 * x, 0.330, 0.010))
        r.add("tip" + s, "wing" + s, (0.120 * x, 0.332, -0.270))
        for n, hip, knee, ankle, foot in LEGS:
            m = v3(x, 1, 1)
            r.add(f"thigh{n}{s}", "body", hip * m)
            r.add(f"shin{n}{s}", f"thigh{n}{s}", knee * m)
            r.add(f"foot{n}{s}", f"shin{n}{s}", ankle * m)
            r.add(f"claw{n}{s}", f"foot{n}{s}", foot * m)
    return r


LEGS = [(1, v3(0.105, 0.165, 0.150), v3(0.265, 0.255, 0.255), v3(0.370, 0.075, 0.375), v3(0.420, 0.012, 0.475)),
        (2, v3(0.120, 0.150, -0.005), v3(0.300, 0.265, -0.030), v3(0.425, 0.070, -0.055), v3(0.530, 0.012, -0.075)),
        (3, v3(0.110, 0.155, -0.120), v3(0.265, 0.270, -0.235), v3(0.360, 0.070, -0.385), v3(0.430, 0.012, -0.490))]


def black(c, shine=1.0):
    """Polished black shell with fine pits."""
    d, _ = cells(c.p, 95, 3)[:2]
    pits = smooth(0.30, 0.10, d)
    cloud = fbm(c.p, 14, 4, 7)
    glow = smooth(0.35, 1.0, c.n[:, 1]) # sky light on the upper side, as a polished shell shows it
    colour = mix(v3(0.022, 0.018, 0.018), v3(0.085, 0.060, 0.050), cloud) + np.outer(glow * 0.055 * shine, v3(0.9, 1.0, 1.15))
    return colour * (1 - 0.35 * pits)[:, None], -0.0012 * pits


def cover_paint(c):
    """The wing covers: olive yellow with black blots, black along the seams."""
    blots = 0
    for scale, seed, cut in ((13, 3, 0.30), (24, 8, 0.24)):
        d = cells(c.p + 0.012 * (fbm(c.p, 40, 2, 2)[:, None] - 0.5), scale, seed)[0]
        pick = fbm(c.p, scale * 0.6, 2, seed + 3)
        blots = np.maximum(blots, smooth(cut, cut - 0.07, d) * smooth(0.48, 0.56, pick))
    cloud = fbm(c.p, 9, 5, 4)
    base = mix(v3(0.345, 0.325, 0.110), v3(0.560, 0.530, 0.225), cloud)
    base = mix(base, v3(0.40, 0.30, 0.10), smooth(0.55, 0.75, fbm(c.p, 5, 3, 12)) * 0.6)
    line = 0.5 + 0.5 * np.cos(c.u * 2 * np.pi * 9)
    base = base * (0.90 + 0.10 * line)[:, None]
    glow = smooth(0.45, 1.0, c.n[:, 1])
    base = base + np.outer(glow * 0.07, v3(1, 1, 1.05))
    edge = np.maximum(smooth(0.055, 0.02, c.u), np.maximum(smooth(0.955, 0.985, c.u), smooth(0.06, 0.02, c.v)))
    out = mix(base, v3(0.03, 0.024, 0.02), np.maximum(blots, edge))
    out = mix(out, v3(0.06, 0.045, 0.035), c.inside)
    return out, 0.0010 * line - 0.0010 * edge


def horn_paint(c):
    col, h = black(c)
    ridges = np.abs(np.sin(c.u * 60)) * smooth(0.15, 0.0, np.abs(c.v - 0.5))
    return col * (1 + 0.25 * ridges)[:, None], h + 0.001 * ridges


def fur_paint(c): # the golden brush under the horn
    streak = noise(c.p, (260, 260, 30), 5)
    return mix(v3(0.30, 0.15, 0.03), v3(0.85, 0.52, 0.16), streak), 0.004 * streak


def wing_paint(c):
    """Smoky membrane with thick veins toward the front edge."""
    veins = 0
    for i, (a, b) in enumerate(((0.02, 0.02), (0.10, 0.06), (0.20, 0.24), (0.32, 0.44), (0.46, 0.64), (0.62, 0.84))):
        line = a + (b - a) * c.u + 0.03 * np.sin(c.u * 3.1)
        veins = np.maximum(veins, smooth(0.022 - 0.0025 * i, 0.006, np.abs(c.v - line)))
    veins = np.maximum(veins, smooth(0.012, 0.004, np.abs(c.u - 0.56 - 0.10 * c.v)) * (c.v < 0.7))
    base = mix(v3(0.56, 0.40, 0.22), v3(0.78, 0.62, 0.40), fbm(c.p, 12, 4, 3))
    base = base * (0.92 + 0.08 * np.sin(c.v * 70 + c.u * 9))[:, None]
    return mix(base, v3(0.16, 0.075, 0.03), veins), 0.002 * veins


def make():
    r = rig_()
    parts = []

    def shell(name, items, triangles, softness=0.0005, cell=0.0062, paint=black, density=1.0):
        s = Soft(r)
        for it in items:
            (s.cone if len(it[0]) == 2 else s.ball)(*(list(it[0]) if len(it[0]) == 2 else [it[0]]), *it[1:])
        parts.append(s.part(name, paint, triangles, cell=cell, softness=softness, density=density))
        return s
    # the under side and the abdomen
    belly = Soft(r)
    belly.ball((0, 0.225, -0.105), (0.160, 0.092, 0.235), "abdomen", 0.03)
    belly.ball((0, 0.220, 0.030), (0.145, 0.088, 0.130), "body", 0.03)

    def rings(c):
        col, h = black(c, 0.4)
        step = 0.5 + 0.5 * np.cos((c.p[:, 2] + 0.35) * 2 * np.pi / 0.062)
        fuzz = noise(c.p, (200, 60, 200), 3)
        col = mix(col, v3(0.24, 0.12, 0.05), 0.5 * smooth(0.6, 1, step) + 0.25 * fuzz * (c.p[:, 1] < 0.18))
        return col, h - 0.004 * smooth(0.7, 1, step)
    parts.append(belly.part("belly", rings, 1300, cell=0.009, softness=0.02))
    # the thorax: a broad black dome that ends in the great upper horn, bent down at its tip
    dome = Soft(r)
    dome.ball((0, 0.268, 0.165), (0.178, 0.118, 0.125), "thorax", 0.03)
    dome.ball((0, 0.305, 0.195), (0.110, 0.098, 0.115), "thorax", 0.04)
    path = [v3(0, 0.352, 0.235), v3(0, 0.398, 0.350), v3(0, 0.420, 0.480), v3(0, 0.418, 0.610), v3(0, 0.388, 0.725), v3(0, 0.340, 0.805)]
    radii = [0.066, 0.043, 0.033, 0.027, 0.021, 0.009]
    for i in range(5):
        dome.cone(path[i], path[i + 1], radii[i], radii[i + 1], "thorax", 0.045 if i == 0 else 0.012)
    for x in (1, -1):
        dome.cone((0.030 * x, 0.390, 0.345), (0.078 * x, 0.392, 0.405), 0.018, 0.006, "thorax", 0.018)
        dome.cone((0.150 * x, 0.245, 0.205), (0.170 * x, 0.235, 0.232), 0.022, 0.010, "thorax", 0.02)
    parts.append(dome.part("thorax", black, 2500, cell=0.0058, softness=0.001))
    # the golden brush under the horn
    for i in range(1, 5):
        a, b = path[i], path[i + 1]
        t = np.linspace(0, 1, 6)
        line = [a + (b - a) * k + v3(0, -(radii[i] + (radii[i + 1] - radii[i]) * k) * 0.78, 0) for k in t]
        parts.append(tube(r, f"brush{i}", line, [0.013 - 0.0016 * i] * 6, "thorax", fur_paint, 6, density=0.7))
    # the head and its lower horn with teeth, bent up
    head = Soft(r)
    head.ball((0, 0.212, 0.315), (0.072, 0.055, 0.070), "head", 0.02)
    head.cone((0, 0.180, 0.350), (0, 0.170, 0.385), 0.046, 0.030, "head", 0.02)
    low = [v3(0, 0.225, 0.355), v3(0, 0.212, 0.440), v3(0, 0.222, 0.530), v3(0, 0.255, 0.615), v3(0, 0.312, 0.685)]
    rl = [0.040, 0.027, 0.023, 0.018, 0.007]
    for i in range(4):
        head.cone(low[i], low[i + 1], rl[i], rl[i + 1], "head", 0.03 if i == 0 else 0.010)
    for z, y, h in ((0.470, 0.238, 0.030), (0.545, 0.250, 0.034), (0.590, 0.270, 0.022)):
        head.cone((0, y - 0.01, z), (0, y + h, z - 0.012), 0.012, 0.004, "head", 0.010)
    parts.append(head.part("head", black, 1700, cell=0.0055, softness=0.001))
    for s, x in (("L", 1), ("R", -1)):
        def eye(c):
            hexed = cells(c.p, 260, 2)[0]
            glint = smooth(0.35, 0.1, np.linalg.norm(c.n - unit(v3(0.5 * np.sign(c.p[:, 0].mean()), 0.7, 0.5)), axis=1))
            return mix(mix(v3(0.10, 0.045, 0.02), v3(0.36, 0.18, 0.07), hexed), v3(0.95, 0.95, 1), glint), None
        parts.append(sphere(r, "eye" + s, (0.066 * x, 0.212, 0.330), (0.016, 0.019, 0.022), "head", eye, 6, density=1.6))
        parts.append(tube(r, "feeler" + s, [r["feeler" + s], v3(0.075 * x, 0.222, 0.365), r["fan" + s]], [0.008, 0.0055, 0.007], "feeler" + s, black, 5, density=0.7))
        for i in range(3):
            d = unit(v3(0.6 * x, 0.12 * (i - 1), 0.6 + 0.16 * (i - 1)))
            parts.append(tube(r, f"fan{s}{i}", [r["fan" + s] + d * k for k in (0, 0.018, 0.040, 0.050)], [0.004, 0.0085, 0.0085, 0.003], "fan" + s, black, 5, density=0.7, squash=0.5))
        # the wing cover: a quarter of an egg, open at the seam
        def cover(u, v, x=x):
            a = u * np.pi * 0.56                       # from the seam round to the side
            t = v
            z = 0.075 - 0.415 * t
            w = 0.188 * np.sqrt(np.clip(1 - ((t - 0.40) / 0.615) ** 2, 0, 1)) + 0.002
            h = 0.158 * np.sqrt(np.clip(1 - ((t - 0.30) / 0.73) ** 2, 0, 1))
            return np.stack([x * (0.0015 + w * np.sin(a)), 0.222 + h * np.cos(a), z], 1)
        parts.append(sheet(r, "cover" + s, cover, 14, 18, "cover" + s, cover_paint, thick=0.007, density=1.5, away=(0.06 * x, 0.23, -0.12)))

        # the flying wing, seen only when it flies: a flat blade that points backward at rest
        def wing(u, v, x=x):
            length = 0.66 * u
            chord = 0.300 * np.sin(np.pi * np.clip(0.10 + 0.86 * u, 0, 1)) ** 0.62
            lead = -0.045 * np.sin(np.pi * u) # the front edge bows out
            sway = lead + chord * v
            return np.stack([x * (0.095 + 0.04 * u - sway + 0.06), 0.330 + 0.010 * np.sin(v * 9) * u, 0.010 - length], 1)
        parts.append(sheet(r, "wing" + s, wing, 14, 6, lambda u, v, p, s=s: {"wing" + s: 1 - smooth(0.30, 0.55, u), "tip" + s: smooth(0.30, 0.55, u)},
                           wing_paint, double=True, mesh="Wings", density=1.0))
        # legs: a rigid tube for each segment, with spurs and two hooks
        for n, *_ in LEGS:
            H, K, A, F = (r[f"{b}{n}{s}"] for b in ("thigh", "shin", "foot", "claw"))
            leg = Soft(r)
            leg.cone(H, K, 0.036, 0.026, f"thigh{n}{s}", 0.004)
            leg.ball(mix(H, K, 0.12), (0.040, 0.034, 0.040), f"thigh{n}{s}", 0.02)
            parts.append(leg.part(f"thigh{n}{s}", black, 230, cell=0.007, softness=0.001))
            shin = Soft(r)
            shin.cone(K, A, 0.021, 0.025, f"shin{n}{s}", 0.004)
            axis = unit(A - K)
            out = unit(np.cross(axis, np.cross(UP, axis)))
            for t, size in ((0.42, 0.030), (0.68, 0.038), (0.95, 0.044)):
                at = mix(K, A, t)
                shin.cone(at + out * 0.012, at + out * (0.018 + size) + axis * 0.018, 0.010, 0.003, f"shin{n}{s}", 0.008)
            shin.cone(A - out * 0.006, A - out * 0.030 + axis * 0.036, 0.011, 0.003, f"shin{n}{s}", 0.008)
            parts.append(shin.part(f"shin{n}{s}", black, 430, cell=0.0055, softness=0.001))
            pts, rad = [], []
            for i in range(5): # five beads
                for k, q in ((0.05, 0.0065), (0.6, 0.0125), (0.95, 0.0105)):
                    pts.append(mix(A, F, (i + k) / 5) + UP * 0.010 * np.sin(np.pi * (i + k) / 5))
                    rad.append(q)
            parts.append(tube(r, f"foot{n}{s}", pts, rad, f"foot{n}{s}", black, 6, density=0.7))
            fwd = unit((F - A) * v3(1, 0, 1))
            side = np.cross(UP, fwd)
            for q in (1, -1):
                parts.append(tube(r, f"claw{n}{s}{q}", [F, F + fwd * 0.022 + side * q * 0.014 + UP * 0.008, F + fwd * 0.042 + side * q * 0.022 - UP * 0.006],
                                  [0.0075, 0.0055, 0.0012], f"claw{n}{s}", black, 5, density=0.6))
    # the small shield between the covers
    parts.append(sphere(r, "shield", (0, 0.372, 0.040), (0.030, 0.012, 0.034), "body", black, 6))
    return r, parts, belly


def clips(r):
    feet = {f"{n}{s}": r[f"foot{n}{s}"] for n in (1, 2, 3) for s in "LR"}
    tripod = {"1L": 0, "2R": 0, "3L": 0, "1R": 0.5, "2L": 0.5, "3R": 0.5}

    def legs(p, at=None, tuck=0.0, f=0):
        """Puts every ankle where it stands (or at its place in `at`); tuck: folded in flight."""
        for k, home in feet.items():
            n, s = k[0], k[1]
            x = 1 if s == "L" else -1
            target = home if at is None else at.get(k, home)
            if tuck < 1:
                r.reach(p, "thigh" + k, "shin" + k, "foot" + k, target, v3(0.35 * x, 1, 0))
                turned(r, p, "foot" + k, euler())
            if tuck > 0:
                sway = 5 * wave(f, 30, int(n) * 0.21 + (x > 0) * 0.13)
                hang = {"thigh" + k: qmul(quat((0, 1, 0), x * (2 - int(n)) * 14), quat((0, 0, 1), x * (-14 + sway))), "shin" + k: quat((0, 0, 1), x * (-22 + sway)),
                        "foot" + k: quat((0, 0, 1), x * -24)}
                for b, q in hang.items():
                    p[b] = q if tuck >= 1 else blend(tuck, {b: p[b]}, {b: q})[b]
        return p

    def wings(p, f, spread):
        """The covers lift out of the way, the wings swing forward to the sides and beat."""
        for s, x in (("L", 1), ("R", -1)):
            p["cover" + s] = qmul(quat((0, 1, 0), -34 * x * spread), qmul(quat((0, 0, 1), 52 * x * spread), quat((1, 0, 0), 34 * spread)))
            beat = wave(f, 4)            # 7 to 8 beats a second: slower than the real 40, so that it reads as a beat
            late = wave(f, 4, -0.12)
            p["wing" + s] = qmul(quat((0, 0, 1), x * (12 + 44 * beat) * spread), qmul(quat((0, 1, 0), -82 * x * spread), quat((0, 0, 1), 18 * x * late * spread)))
            p["tip" + s] = quat((0, 0, 1), 0) if spread == 0 else quat((1, 0, 0), 22 * late * spread)
        return p

    def feelers(p, f):
        for s, x in (("L", 1), ("R", -1)):
            p["feeler" + s] = euler(8 * wave(f, 40, 0.3 * x), 9 * wave(f, 40, 0.1 * x), 0)
            p["fan" + s] = euler(0, 10 * wave(f, 20, 0.2 * x), 0)

    def base(f=0, dy=0.0, dz=0.0, nod=0.0, roll=0.0, turn=0.0, horns=0.0, at=None, tuck=0.0, spread=0.0, root=None, rootq=None):
        p = {"root": (rootq if rootq is not None else euler(), root if root is not None else np.zeros(3)), "body": (euler(nod, turn, roll), v3(0, dy, dz)),
             "thorax": euler(horns * 0.4), "head": euler(-horns)}
        if at is None and root is not None and tuck < 1: # the feet go along with the root
            at = {k: h + root for k, h in feet.items()}
        legs(p, at, tuck, f)
        wings(p, f, spread)
        feelers(p, f)
        return p

    def idle(f, n=120):
        breathe = wave(f, 60)
        step = dict(feet)
        lift = keys(f, (70, 0), (76, 1), (82, 0))
        step["1L"] = feet["1L"] + v3(0, 0.05 * lift, 0.03 * lift)
        p = base(f, dy=0.004 * breathe, nod=0.6 * breathe, horns=3 * wave(f, 60, 0.2) + 5 * keys(f, (66, 0), (78, 1), (92, 0)), turn=2.5 * wave(f, 120), at=step)
        p["abdomen"] = euler(1.2 * wave(f, 30))
        return p

    def walk(f, n, reach, beat):
        at = {}
        for k, home in feet.items():
            t = (f / beat + tripod[k]) % 1
            if t < 0.5: # in the air, going forward
                z, y = -1 + 4 * t, np.sin(np.pi * 2 * t)
            else:
                z, y = 1 - 4 * (t - 0.5), 0
            at[k] = home + v3(0, 0.055 * y, 0.07 * z * reach)
        return at

    def charge(f, n=56): # runs in on three legs at a time and tosses with both horns
        go = keys(f, (3, 0), (28, 1), (33, 1), (55, 0))
        toss = keys(f, (22, 0), (27, -0.6), (32, 1), (36, 1), (48, 0))
        run = smooth(0, 5, f) * (1 - smooth(50, 55, f))
        at = walk(f, n, run, 9)
        rock = 1.5 * run * wave(f, 9)
        root = v3(0, 0, 0.62 * go)
        p = base(f, nod=-13 * toss, dy=0.02 * toss, roll=rock, horns=9 * toss, at={k: (at[k] * run + feet[k] * (1 - run)) + root for k in at}, root=root)
        return p

    def pinch(f, n=50): # opens the horns, closes them on the target
        open_, shut = keys(f, (0, 0), (15, 1), (20, 1), (25, 0)), keys(f, (20, 0), (25, 1), (31, 1), (46, 0))
        p = base(f, dz=-0.06 * open_ + 0.13 * shut, dy=0.02 * open_, nod=-6 * open_ + 4 * shut)
        p["head"] = euler(26 * open_ - 13 * shut)
        p["thorax"] = euler(-9 * open_ + 7 * shut)
        return p

    def lift(f, n=60): # digs the horn under the target and heaves it up
        dig, up = keys(f, (0, 0), (18, 1), (23, 1), (30, 0)), keys(f, (22, 0), (30, 1), (37, 1), (56, 0))
        return base(f, dz=0.05 * dig + 0.09 * up, dy=-0.045 * dig + 0.065 * up, nod=11 * dig - 24 * up, horns=-6 * dig + 12 * up)

    def hover(f, up):
        return v3(0.012 * wave(f, 40), up * (0.42 + 0.03 * wave(f, 24)), 0)

    def dive(f, n=66): # takes off, dives into the target, lands where it stood
        open_ = keys(f, (0, 0), (8, 1), (56, 1), (65, 0))
        up = keys(f, (6, 0), (20, 1), (27, 1), (35, 0.35), (44, 0.8), (60, 0))
        go = keys(f, (20, 0), (26, -0.10), (35, 1), (38, 1), (56, 0))
        tuck = keys(f, (6, 0), (14, 1), (48, 1), (60, 0))
        pitch = keys(f, (6, 0), (16, -22), (26, -16), (33, 20), (40, -26), (52, -14), (62, 0))
        return base(f, nod=0, root=v3(0, 0.52 * up, 0.85 * go), rootq=euler(pitch), tuck=tuck, spread=open_)

    def buzz(f, n=60): # opens its covers and beats its wings, half off the ground
        open_ = keys(f, (0, 0), (10, 1), (48, 1), (59, 0))
        rise = keys(f, (6, 0), (22, 1), (42, 1), (56, 0))
        p = base(f, dy=0.045 * rise + 0.004 * wave(f, 4) * open_, nod=-13 * rise, horns=8 * rise, spread=open_)
        return p

    def flinch(f, n=24):
        k = keys(f, (0, 0), (4, 1), (9, 0.8), (23, 0))
        return base(f, dz=-0.055 * k, dy=-0.02 * k, nod=-9 * k, roll=7 * k, horns=-10 * k)

    def curled(k, f=0):
        """The legs folded over the under side, as a dead beetle holds them."""
        p = {}
        for key in feet:
            n, x = int(key[0]), 1 if key[1] == "L" else -1
            q = 4 * wave(f, 14, n * 0.3 + (x > 0) * 0.5) * k
            p["thigh" + key] = qmul(quat((0, 1, 0), x * (n - 2) * 22), quat((0, 0, 1), x * (-32 + q)))
            p["shin" + key] = quat((0, 0, 1), x * (-62 + q))
            p["foot" + key] = quat((0, 0, 1), x * -40)
        return p

    def collapse(f, n=70): # tips over onto its back, the legs fold in
        k, fold = keys(f, (4, 0), (14, 0.25), (30, 1), (70, 1)), keys(f, (24, 0), (52, 1), (70, 1))
        rock = 9 * np.exp(-max(f - 30, 0) / 11) * np.sin(max(f - 30, 0) * 0.55)
        a = 180 * k + rock
        lift_ = 0.18 * np.sin(np.pi * k)
        p = base(f)
        # its back is 0.375 above the ground: turned over, it lies on it
        rest = v3(0, 0.390, 0)
        p["root"] = (euler(0, 0, a), v3(0.24 * np.sin(np.radians(a)) + 0.10 * k, rest[1] * 0.5 * (1 - np.cos(np.radians(a))) + lift_ * 0.7, 0))
        flail = curled(1, 0)
        for key in feet:
            n_, x = int(key[0]), 1 if key[1] == "L" else -1
            for b in ("thigh", "shin", "foot"):
                loose = qmul(p[b + key], quat((0, 0, 1), 16 * k * (1 - fold) * wave(f, 9, n_ * 0.3 + (x > 0) * 0.5)))
                p[b + key] = blend(fold, {"b": loose}, {"b": flail[b + key]})["b"]
        return p

    def sleep(f, n=90): # belly on the ground, legs drawn in
        b = wave(f, 90)
        at = {k: v3(h[0] * 0.86, h[1], h[2] * 0.86) for k, h in feet.items()}
        p = base(f, dy=-0.098 + 0.004 * b, nod=4, horns=-9 + b, at=at)
        for s, x in (("L", 1), ("R", -1)):
            p["feeler" + s], p["fan" + s] = euler(20, -40 * x), euler(0, -20 * x)
        return p

    def arrive(f, n=60): # flies in from above
        up = keys(f, (0, 1), (30, 0.1), (38, 0))
        open_ = keys(f, (0, 1), (38, 1), (50, 0))
        tuck = keys(f, (0, 1), (24, 1), (36, 0))
        return base(f, root=v3(0, 0.95 * up, -0.25 * up), rootq=euler(-16 * smooth(0, 0.3, up)), tuck=tuck, spread=open_, horns=6 * keys(f, (38, 0), (46, 1), (58, 0)))
    return {"Idle": (120, idle), "Charge": (56, charge), "Pinch": (50, pinch), "Lift": (60, lift), "Dive": (66, dive), "Buzz": (60, buzz), "Flinch": (24, flinch),
            "Collapse": (70, collapse), "Sleep": (90, sleep), "Arrive": (60, arrive)}


if __name__ == "__main__":
    r, parts, soft = make()
    build(sys.argv[1], r, parts, clips(r), occluders=soft.distance)
