"""Red-tailed hawk (Buteo jamaicensis): every flight feather has a joint of its own, so that a wing beats, spreads and folds."""
import sys

from kit import *

Y = 0.40
SHOULDER, ELBOW, WRIST, TIP = v3(0.058, Y + 0.045, 0.075), v3(0.190, Y + 0.052, 0.020), v3(0.350, Y + 0.055, 0.090), v3(0.455, Y + 0.052, 0.072)
PRIMARIES, SECONDARIES, TERTIALS, TAIL = 10, 9, 3, 6 # tail: for each side
BODY, NECK, LEG = 1, 2, 3


def heading(d): # degrees from straight out to the side toward the back, for the left wing
    return np.degrees(np.arctan2(-d[2], d[0]))


def feathers():
    """name, the bone it sits on, its base, its direction at rest (degrees), length, width"""
    out = []
    for k in range(PRIMARIES):
        t = k / (PRIMARIES - 1)
        size = np.interp(k, [0, 3, 6, 8, 9], [0.290, 0.350, 0.405, 0.395, 0.330])
        out.append((f"p{k}", "hand", mix(WRIST, TIP, 0.05 + 0.92 * t), 80 - 74 * t ** 0.85, size, 0.066 - 0.018 * t))
    for k in range(SECONDARIES):
        t = k / (SECONDARIES - 1)
        out.append((f"s{k}", "fore", mix(ELBOW, WRIST, 0.02 + 0.94 * t), 92 - 11 * t, 0.262 + 0.020 * t, 0.060))
    for k in range(TERTIALS):
        out.append((f"t{k}", "upper", mix(SHOULDER, ELBOW, 0.30 + 0.28 * k), 96 - 2 * k, 0.205 + 0.022 * k, 0.066))
    return out


FEATHERS = feathers()


def pointing(deg, x):
    a = np.radians(deg)
    return v3(x * np.cos(a), 0, -np.sin(a))


def rig_():
    r = Rig()
    r.add("root", None, (0, 0, 0))
    r.add("body", "root", (0, Y, 0))
    r.add("neck", "body", (0, Y + 0.020, 0.125))
    r.add("head", "neck", (0, Y + 0.045, 0.190))
    r.add("jaw", "head", (0, Y + 0.040, 0.232))
    r.add("tail", "body", (0, Y + 0.010, -0.170))
    for s, x in (("L", 1), ("R", -1)):
        m = v3(x, 1, 1)
        r.add("upper" + s, "body", SHOULDER * m)
        r.add("fore" + s, "upper" + s, ELBOW * m)
        r.add("hand" + s, "fore" + s, WRIST * m)
        for name, bone, at, *_ in FEATHERS:
            r.add(name + s, bone + s, at * m)
        for k in range(TAIL):
            r.add(f"tail{k}{s}", "tail", v3(x * (0.003 + 0.0055 * k), Y + 0.012 - 0.0022 * k, -0.175))
        r.add("thigh" + s, "body", v3(0.042 * x, Y - 0.040, -0.035))
        r.add("shank" + s, "thigh" + s, v3(0.052 * x, Y - 0.140, -0.045))
        r.add("foot" + s, "shank" + s, v3(0.055 * x, Y - 0.240, -0.020))
        r.add("toes" + s, "foot" + s, v3(0.055 * x, Y - 0.247, -0.010))
        r.add("hind" + s, "foot" + s, v3(0.055 * x, Y - 0.247, -0.026))
    return r


def plumage(c):
    """Rows of small feathers: dark brown with pale rims above, cream below with a streaked band across the belly."""
    p = c.p
    d1, d2, number = cells(p * v3(1.25, 1.25, 0.72) + 0.004 * (fbm(p, 60, 2, 3)[:, None] - 0.5), 58, 4)[:3]
    number = number if np.ndim(number) == 1 else d1
    edge = smooth(0.16, 0.03, d2 - d1)
    barb = noise(p, (240, 240, 30), 6)
    shade = fbm(p, 14, 4, 8)
    brown = mix(v3(0.190, 0.115, 0.070), v3(0.390, 0.265, 0.175), 0.5 * shade + 0.5 * barb)
    brown = mix(brown, v3(0.660, 0.500, 0.350), edge * 0.45)
    pale = smooth(0.62, 0.72, noise(p, 60, 13)) * smooth(Y + 0.02, Y + 0.06, p[:, 1]) * smooth(0.12, 0.02, p[:, 2])
    brown = mix(brown, v3(0.80, 0.70, 0.58), pale * 0.5)
    cream = mix(v3(0.780, 0.680, 0.545), v3(0.930, 0.880, 0.790), barb)
    cream = cream * (1 - 0.16 * edge)[:, None]
    streak = smooth(0.56, 0.68, noise(p, (75, 75, 15), 17))
    band = np.exp(-((p[:, 2] + 0.020) / 0.055) ** 2)
    cream = mix(cream, v3(0.290, 0.165, 0.095), streak * (0.22 + 0.75 * band))
    rusty = smooth(0.05, 0.13, p[:, 2]) * smooth(0.20, 0.13, p[:, 2])
    cream = mix(cream, v3(0.690, 0.400, 0.225), rusty * 0.55 * shade * 1.5)
    level = Y - 0.004 + 0.022 * smooth(0.02, -0.18, p[:, 2]) + 0.012 * smooth(0.15, 0.24, p[:, 2]) + 0.016 * (shade - 0.5)
    below = smooth(level + 0.012, level - 0.012, p[:, 1])
    out = mix(brown, cream, below)
    # the head: brown hood, a dark streak from the beak, a pale brow
    head = smooth(0.165, 0.200, p[:, 2])
    x, y, z = np.abs(p[:, 0]), p[:, 1] - Y, p[:, 2]
    out = mix(out, brown * v3(1.12, 0.94, 0.80), head * smooth(0.012, 0.024, y) * 0.8)
    brow = smooth(0.0065, 0.002, np.abs(y - 0.0685 + 0.12 * (z - 0.232))) * smooth(0.19, 0.21, z) * (x > 0.015)
    out = mix(out, v3(0.770, 0.640, 0.480), brow * 0.6)
    cheek = smooth(0.012, 0.005, np.abs(y - 0.024 - 0.45 * (z - 0.215))) * smooth(0.185, 0.205, z) * smooth(0.262, 0.240, z)
    out = mix(out, v3(0.120, 0.070, 0.045), cheek * 0.65)
    round_ = smooth(0.0190, 0.0120, np.hypot(z - 0.2330, y - 0.0560)) * (x > 0.015)
    out = mix(out, v3(0.110, 0.075, 0.055), round_)
    legs = c.near(LEG, 0.012)
    out = mix(out, mix(v3(0.660, 0.460, 0.300), v3(0.880, 0.760, 0.610), barb), legs * 0.8)
    return out, 0.0030 * (1 - edge) + 0.0012 * barb


def feather_paint(kind, k, seed):
    def paint(c):
        shaft = smooth(0.055, 0.020, np.abs(c.v - 0.5))
        barbs = 0.5 + 0.5 * np.sin((c.u * 1.0 + np.abs(c.v - 0.5) * 0.35) * 210)
        cloud = noise(c.p, 30, seed)
        wave_ = np.sin((c.u + 0.05 * np.abs(c.v - 0.5) + 0.004 * seed % 0.05) * 2 * np.pi * (7.5 if kind == "flight" else 6))
        bar = smooth(0.35, 0.65, wave_) * smooth(0.10, 0.25, c.u)
        end = smooth(0.80, 0.86, c.u) * smooth(0.985, 0.955, c.u)
        rim = np.maximum(smooth(0.955, 0.985, c.u), 0.6 * smooth(0.10, 0.03, np.minimum(c.v, 1 - c.v)))
        if kind == "tail":
            top = mix(v3(0.560, 0.235, 0.095), v3(0.760, 0.370, 0.170), cloud)
            top = mix(top, v3(0.140, 0.075, 0.045), end * 0.95)
            top = mix(top, v3(0.880, 0.720, 0.560), smooth(0.965, 0.985, c.u))
            low = mix(v3(0.840, 0.620, 0.500), v3(0.930, 0.780, 0.680), cloud)
            low = mix(low, v3(0.420, 0.240, 0.180), end * 0.6)
        elif kind == "flight":
            top = mix(v3(0.200, 0.125, 0.080), v3(0.370, 0.250, 0.165), cloud)
            top = mix(top, v3(0.100, 0.062, 0.042), bar * 0.75)
            top = mix(top, v3(0.560, 0.440, 0.330), rim * 0.45)
            low = mix(v3(0.800, 0.745, 0.675), v3(0.920, 0.880, 0.820), cloud)
            low = mix(low, v3(0.430, 0.350, 0.290), bar * 0.55)
            low = mix(low, v3(0.130, 0.095, 0.080), smooth(0.80, 0.90, c.u) if k is None else smooth(0.60, 0.82, c.u) * 0.95)
        else:
            top = mix(v3(0.215, 0.130, 0.080), v3(0.420, 0.285, 0.185), cloud)
            top = mix(top, v3(0.700, 0.545, 0.390), rim * 0.65)
            low = mix(v3(0.780, 0.640, 0.500), v3(0.900, 0.810, 0.700), cloud)
            low = mix(low, v3(0.480, 0.290, 0.190), smooth(0.55, 0.75, noise(c.p, 70, seed + 3)) * 0.55)
        out = mix(top, low, c.inside)
        out = out * (0.90 + 0.12 * barbs)[:, None]
        return mix(out, mix(v3(0.10, 0.06, 0.04), v3(0.90, 0.84, 0.74), c.inside), shaft * 0.8), 0.0010 * shaft + 0.0004 * barbs
    return paint


def make():
    r = rig_()
    b = Soft(r)
    b.ball((0, Y - 0.006, 0.068), (0.080, 0.080, 0.112), "body", 0.03, BODY)
    b.ball((0, Y - 0.004, -0.050), (0.068, 0.066, 0.130), "body", 0.05, BODY)
    b.cone((0, Y, -0.12), (0, Y + 0.008, -0.215), 0.046, 0.024, "body", 0.05, BODY)
    b.cone((0, Y + 0.010, 0.125), (0, Y + 0.040, 0.190), 0.058, 0.044, "neck", 0.04, NECK)
    b.ball((0, Y + 0.052, 0.212), (0.0420, 0.0390, 0.0480), "head", 0.025, NECK)
    for s, x in (("L", 1), ("R", -1)):
        m = v3(x, 1, 1)
        b.cone((0.010 * x, Y + 0.0745, 0.238), (0.030 * x, Y + 0.0700, 0.236), 0.010, 0.0105, "head", 0.010, NECK)
        S, E, W, T = SHOULDER * m, ELBOW * m, WRIST * m, TIP * m
        thin = (UP, 0.62)
        b.cone(S, E, 0.036, 0.026, "upper" + s, 0.035, BODY, thin)
        b.cone(E, W, 0.025, 0.021, "fore" + s, 0.018, BODY, thin)
        b.cone(W, T, 0.021, 0.009, "hand" + s, 0.012, BODY, thin)
        H, A = r["thigh" + s], r["shank" + s]
        b.cone(H, mix(H, A, 0.45), 0.040, 0.034, "thigh" + s, 0.03, LEG)
        b.cone(mix(H, A, 0.45), A, 0.034, 0.013, "thigh" + s, 0.02, LEG)
    fluffy = lambda p: 0.006 * (fbm(p, (60, 60, 26), 3, 3) - 0.45)
    parts = [b.part("body", plumage, 2400, cell=0.0055, softness=0.014, displace=fluffy)]

    def feather(name, bone, base, d, length, width, paint, lift=0.0, bow=0.05, nu=4, nv=2):
        side = np.cross(d, UP)

        def f(u, v):
            w = width * np.interp(u, [0, 0.10, 0.35, 0.75, 0.90, 1], [0.25, 0.62, 1, 0.98, 0.72, 0.16])
            q = np.outer(u * length, d) + np.outer((v - 0.5) * w, side)
            return base + q + np.outer(lift - bow * length * u ** 2 - 0.10 * np.abs(v - 0.5) * w, UP)
        us = [0, 0.25, 0.75, 0.92, 1] if nu == 4 else [0, 0.72, 1]
        parts.append(sheet(r, name, f, nu, nv, bone, paint, double=True, us=us, density=0.95 if nu == 4 else 0.8, away=base - UP * 9))
    for s, x in (("L", 1), ("R", -1)):
        m = v3(x, 1, 1)
        for i, (name, bone, at, deg, length, width) in enumerate(FEATHERS):
            d, base = pointing(deg, x), at * m
            up = 0.0016 * (i % 2) # neighbours overlap instead of cutting through each other
            feather(name + s, name + s, base, d, length, width, feather_paint("flight", 1 if name[0] == "p" else None, i), up)
            if name[0] == "p":
                feather("c" + name + s, name + s, base, d, length * 0.42, width * 0.98, feather_paint("cover", k=None, seed=i + 20), 0.007 + up, nu=2, nv=1)
            else:
                feather("c" + name + s, name + s, base + v3(0, 0, 0.012), d, length * 0.56, width * 0.98, feather_paint("cover", k=None, seed=i + 20), 0.009 + up, nu=2, nv=1)
                feather("d" + name + s, name + s, base + v3(0, 0, 0.022), d, length * 0.34, width * 0.95, feather_paint("cover", k=None, seed=i + 40), 0.016 + up, nu=2, nv=1)
            feather("u" + name + s, name + s, base, d, length * 0.40, width * 0.98, feather_paint("cover", k=None, seed=i + 60), -0.010 - up, bow=0.02, nu=2, nv=1)
        for k in range(TAIL):
            a = np.radians(3 + 5.5 * k)
            d = v3(x * np.sin(a), 0, -np.cos(a))
            feather(f"tail{k}{s}", f"tail{k}{s}", r[f"tail{k}{s}"], d, 0.262 - 0.004 * k, 0.050, feather_paint("tail", k, k + 80), 0, bow=0.03, nv=1)
        # eyes, legs and claws

        def eye(c, x=x):
            out = unit(v3(x, 0.02, 0.42))
            a = np.linalg.norm(c.n - out, axis=1)
            iris = mix(v3(0.80, 0.50, 0.14), v3(0.42, 0.21, 0.06), smooth(0.55, 0.95, a))
            col = mix(v3(0.01, 0.01, 0.01), iris, smooth(0.42, 0.50, a))
            return mix(col, v3(1, 1, 1), smooth(0.24, 0.12, np.linalg.norm(c.n - unit(v3(x, 0.5, 0.6)), axis=1))), None
        parts.append(sphere(r, "eye" + s, (0.0318 * x, Y + 0.0560, 0.2335), 0.0112, "head", eye, 5, density=2.4))

        def horny(c):
            ring = np.abs(np.sin(c.u * 34))
            return mix(v3(0.620, 0.430, 0.090), v3(0.930, 0.740, 0.250), ring * 0.6 + 0.4 * noise(c.p, 200, 4)), 0.0008 * ring

        def talon(c):
            return mix(v3(0.10, 0.09, 0.09), v3(0.03, 0.028, 0.03), c.u), None
        A, F = r["shank" + s], r["foot" + s]
        parts.append(tube(r, "leg" + s, [A + (F - A) * t for t in (-0.05, 0.3, 0.85, 1.08)], [0.0125, 0.0100, 0.0100, 0.0115], "shank" + s, horny, 5, density=0.9))
        for q, (dx, dz, long) in enumerate(((0.55, 0.85, 0.052), (0.02, 1.0, 0.064), (-0.55, 0.85, 0.050), (-0.12, -1.0, 0.036))):
            bone = ("toes" if dz > 0 else "hind") + s
            d = unit(v3(dx * x, 0, dz))
            o = r[bone] + v3(0, 0.002, 0)
            line = [o - d * 0.006, o + d * long * 0.35 + UP * 0.006, o + d * long * 0.75 + UP * 0.003, o + d * long - UP * 0.002]
            parts.append(tube(r, f"toe{s}{q}", line, [0.0095, 0.0085, 0.0078, 0.0070], bone, horny, 4, density=0.8))
            n = o + d * long
            parts.append(tube(r, f"talon{s}{q}", [n - UP * 0.001, n + d * 0.013 - UP * 0.002, n + d * 0.023 - UP * 0.011, n + d * 0.026 - UP * 0.022],
                              [0.0058, 0.0048, 0.0030, 0.0005], bone, talon, 3, density=0.7))
    # the beak: yellow at its base, black toward the hook

    def beak(c):
        z = c.p[:, 2]
        out = mix(v3(0.900, 0.720, 0.220), v3(0.260, 0.270, 0.310), smooth(0.263, 0.268, z))
        out = mix(out, v3(0.055, 0.052, 0.060), smooth(0.272, 0.290, z))
        nose = smooth(0.0036, 0.0020, np.linalg.norm(np.abs(c.p) - v3(0.0098, Y + 0.0535, 0.259), axis=1))
        return mix(out, v3(0.03, 0.02, 0.02), nose), None
    k = Soft(r)
    k.cone((0, Y + 0.0475, 0.246), (0, Y + 0.0480, 0.262), 0.0155, 0.0145, "head", 0.006)
    k.cone((0, Y + 0.0480, 0.262), (0, Y + 0.0430, 0.281), 0.0140, 0.0100, "head", 0.006)
    k.cone((0, Y + 0.0430, 0.281), (0, Y + 0.0270, 0.2905), 0.0095, 0.0022, "head", 0.006)
    parts.append(k.part("beak", beak, 170, cell=0.0032, softness=0.001, density=1.8))
    j = Soft(r)
    j.cone((0, Y + 0.0345, 0.238), (0, Y + 0.0320, 0.274), 0.0105, 0.0055, "jaw", 0.004, 0, (UP, 0.6))
    parts.append(j.part("jaw", beak, 60, cell=0.0034, softness=0.001, density=1.4))
    return r, parts, b


def clips(r):
    REST = {"upper": heading(ELBOW - SHOULDER), "fore": heading(WRIST - ELBOW), "hand": heading(TIP - WRIST)}
    FOLDED = {"upper": 74, "fore": -74, "hand": 84}
    AIR = 0.86

    def wing(p, s, fold=0.0, up=0.0, late=0.0, sweep=0.0, twist=0.0, spread=1.0):
        """fold: 0 spread, 1 folded on the back. up: the whole wing raised, degrees; late: how far its outer parts lag."""
        x = 1 if s == "L" else -1
        yaw = {b: (REST[b] * (1 - fold) + FOLDED[b] * fold) for b in REST}
        yaw["upper"] += sweep
        yaw["fore"] += sweep * 0.8
        yaw["hand"] += sweep * 1.6 * (1 - fold)
        flat = lambda b, a: quat((0, 1, 0), x * a)
        lean = 66 * fold
        p["upper" + s] = qmul(quat((0, 0, 1), x * (up - lean)), qmul(quat((1, 0, 0), twist), flat("upper", yaw["upper"] - REST["upper"])))
        world = {b: yaw[b] - REST[b] for b in REST}
        p["fore" + s] = qmul(quat((0, 0, 1), x * late * 0.55), flat("fore", world["fore"] - world["upper"]))
        p["hand" + s] = qmul(quat((0, 0, 1), x * late), flat("hand", world["hand"] - world["fore"]))
        for i, (name, bone, at, deg, *_) in enumerate(FEATHERS):
            k = int(name[1:])
            closed = {"p": 90 + 0.5 * k, "s": 91, "t": 92}[name[0]]
            open_ = deg if name[0] != "p" else 80 - (80 - deg) * spread
            want = (open_ + sweep * 0.5 * (1 - fold)) * (1 - fold) + closed * fold
            bend = quat(unit(np.cross(pointing(deg, x), UP)), late * (0.30 if name[0] == "p" else 0.10))
            p[name + s] = qmul(quat((0, 1, 0), x * (want - deg - world[bone])), bend)

    def tail(p, open_=1.0, pitch=0.0, turn=0.0):
        p["tail"] = euler(pitch, turn)
        for s, x in (("L", 1), ("R", -1)):
            for k in range(TAIL):
                p[f"tail{k}{s}"] = euler(0, -x * (open_ - 0.35) * 6.0 * (k + 0.4), 0)

    def legs(p, tuck=1.0, reach=0.0, grip=0.4):
        """tuck: trailing under the tail; reach: stretched forward to strike."""
        for s, x in (("L", 1), ("R", -1)):
            p["thigh" + s] = euler(42 * tuck - 34 * reach, 0, 5 * x * reach)
            p["shank" + s] = euler(26 * tuck - 24 * reach)
            p["foot" + s] = euler(34 * tuck - 14 * reach)
            p["toes" + s] = euler(62 * grip)
            p["hind" + s] = euler(-50 * grip)

    def fly(f, n=18, amp=1.0, pitch=-34.0, nod=0.0, turn=0.0, roll=0.0, at=(0, 0, 0), fan=1.0, reach=0.0, tuck=0.6, grip=0.5, mouth=0.0, sweep=None, look=0.0):
        """Beating its wings in place: the outer wing follows the inner one, the wing half folds on the way up."""
        a = 2 * np.pi * f / n
        beat = np.cos(a) + 0.16 * np.cos(2 * a) - 0.05 # quick down, slower up
        rising = max(0.0, -np.sin(a)) # 1 in the middle of the way up
        lag = np.sin(a - 0.35)
        p = {"root": (euler(), v3(0, 0, 0)), "body": (euler(pitch - 2.5 * np.sin(a), turn, roll), v3(0, AIR - Y - 0.030 * np.cos(a - 0.9) * amp, 0) + v3(*at))}
        level = -pitch + 6
        p["neck"] = euler(level * 0.45 + nod * 0.5, look * 0.5, -roll * 0.4)
        p["head"] = euler(level * 0.55 + nod * 0.5, look * 0.5, -roll * 0.4)
        p["jaw"] = euler(mouth * 30)
        for s in "LR":
            wing(p, s, 0.30 * rising * amp, 10 + 44 * beat * amp, 19 * lag * amp, (6 * rising - 8 * max(np.sin(a), 0)) * amp if sweep is None else sweep, 12 * np.sin(a) * amp - 6, 1.0)
        tail(p, fan, 20 * smooth(5, -20, pitch) + 5 * np.sin(a + 0.6) * amp)
        legs(p, tuck, reach, grip)
        return p

    def stand(f, look=0.0, nod=0.0, crouch=0.0, ruffle=0.0, pitch=-41.0, mouth=0.0, tilt=0.0):
        """On its feet with folded wings."""
        br = wave(f, 60)
        p = {"root": (euler(), v3(0, 0, 0)), "body": (euler(pitch + br * 0.8), v3(0, -Y + 0.262 + 0.002 * br - 0.05 * crouch, -0.03))}
        level = -pitch
        p["neck"] = euler(level * 0.4 + nod * 0.5, look * 0.4)
        p["head"] = euler(level * 0.6 + nod * 0.5, look * 0.6, tilt)
        p["jaw"] = euler(mouth * 30)
        for s in "LR":
            wing(p, s, 1 - 0.20 * ruffle, 0 + 10 * ruffle, 0)
        tail(p, 0.0 + 0.6 * ruffle, 8)
        for s, x in (("L", 1), ("R", -1)):
            r.reach(p, "thigh" + s, "shank" + s, "foot" + s, v3(0.058 * x, 0.021, 0.015), v3(0.1 * x, 0, -1))
            turned(r, p, "foot" + s, euler(0, 8 * x))
            p["toes" + s], p["hind" + s] = euler(4), euler(-4)
        return p

    def from_ground(f, n, p, up=9, down=12):
        """An attack in the air, begun and ended on its feet."""
        k = keys(f, (0, 0), (up, 1), (n - down, 1), (n - 1, 0))
        return p if k >= 1 else blend(k, stand(f), p)

    def idle(f, air):
        look = keys(f, (0, 0), (20, 0), (28, 1), (46, 1), (56, -0.7), (74, -0.7), (84, 0), (90, 0))
        if air:
            return fly(f, 18, look=14 * look, roll=2.5 * wave(f, 90), at=(0.02 * wave(f, 90), 0.02 * wave(f, 45), 0))
        return stand(f, 34 * look, 0, tilt=10 * keys(f, (28, 0), (34, 1), (42, 1), (48, 0)))

    def talons(f, air, n=60): # swings its feet forward and drops on the target
        back, hit = keys(f, (0, 0), (15, 1), (21, 0)), keys(f, (16, 0), (29, 1), (35, 1), (54, 0))
        reach = keys(f, (10, 0), (22, 1), (36, 1), (50, 0))
        shut = keys(f, (27, 0), (31, 1), (40, 1), (52, 0))
        p = fly(f, 15, pitch=-34 - 24 * reach, at=(0, 0.20 * back - 0.12 * hit, -0.10 * back + 0.66 * hit), reach=reach, tuck=0.6 * (1 - reach), grip=0.5 - 0.75 * reach * (1 - shut) + 0.5 * shut,
                fan=1 + 0.4 * reach, mouth=0.7 * keys(f, (18, 0), (26, 1), (34, 0)))
        return p if air else from_ground(f, 60, p)

    def swoop(f, air, n=66): # climbs, folds its wings half and dives through the target, turns back
        climb = keys(f, (0, 0), (18, 1), (25, 0.7), (34, 0), (48, 0.35), (64, 0))
        go = keys(f, (14, 0), (20, -0.12), (34, 1), (38, 1.02), (62, 0))
        tuck = keys(f, (17, 0), (23, 1), (32, 1), (37, 0))
        pitch = keys(f, (0, -34), (14, -48), (22, 26), (31, 12), (38, -50), (52, -40), (65, -34))
        p = fly(f, 15, amp=1 - 0.92 * tuck, pitch=pitch, at=(0, 0.42 * climb - 0.14 * keys(f, (24, 0), (33, 1), (42, 0)), 0.80 * go), fan=1 - 0.8 * tuck, tuck=1.0, grip=0.7)
        if tuck > 0:
            q = dict(p)
            for s in "LR":
                wing(q, s, 0.50, 8, -6, 26, 0, 0.7)
            p = blend(tuck, p, q)
        return p if air else from_ground(f, 66, p, 8, 10)

    def wing_slap(f, air, n=50): # rolls and beats the left wing across the target
        wind, hit = keys(f, (0, 0), (15, 1), (20, 1), (25, 0)), keys(f, (20, 0), (26, 1), (30, 1), (46, 0))
        p = fly(f, 16, amp=1 - 0.6 * max(wind, hit), roll=-26 * wind + 22 * hit, turn=30 * wind - 58 * hit, at=(0, 0.06 * wind, -0.04 * wind + 0.34 * hit), look=-20 * wind + 40 * hit)
        q = dict(p)
        wing(q, "L", 0.0, 62 * wind - 26 * hit, 14 * wind - 26 * hit, -12 * wind - 26 * hit, 0)
        k = max(wind, hit)
        p = blend(k, p, q)
        return p if air else from_ground(f, 50, p, 8, 12)

    def gust(f, air, n=60): # two great forward beats
        k = keys(f, (0, 0), (10, 1), (46, 1), (59, 0))
        a = keys(f, (0, 0), (12, 1), (20, -1), (28, 1), (36, -1), (46, 0))
        p = fly(f, 15, amp=1 - 0.95 * k, pitch=-34 - 22 * k, at=(0, 0.05 * k - 0.04 * a * k, -0.06 * k - 0.05 * a * k), fan=1 + 0.3 * k)
        q = dict(p)
        v = keys(f, (0, 0), (14, 0), (22, -1), (30, 0.3), (38, -1), (48, 0))
        for s in "LR":
            wing(q, s, 0.0, 8 + 44 * a, 22 * v, -14 + 24 * a, 16 * a)
        p = blend(k, p, q)
        return p if air else from_ground(f, 60, p, 10, 12)

    def scream(f, air, n=64):
        k = keys(f, (0, 0), (14, 1), (46, 1), (62, 0))
        if air:
            return fly(f, 16, nod=-24 * k, mouth=k * (0.85 + 0.15 * wave(f, 6)), pitch=-34 - 10 * k, fan=1 + 0.3 * k)
        p = stand(f, 0, -22 * k, 0, 0, -41 + 8 * k, k * (0.85 + 0.15 * wave(f, 6)))
        for s in "LR": # wings half open
            wing(p, s, 1 - 0.72 * k, 26 * k, 5 * k * wave(f, 8))
        tail(p, 0.8 * k, 8)
        return p

    def flinch(f, air, n=24):
        k = keys(f, (0, 0), (4, 1), (9, 0.8), (23, 0))
        if air:
            return fly(f, 12, pitch=-34 - 22 * k, roll=14 * k, nod=26 * k, at=(0, -0.05 * k, -0.12 * k), mouth=0.8 * k)
        p = stand(f, -24 * k, 18 * k, 0.4 * k, 0, -41 - 14 * k, 0.8 * k)
        for s in "LR":
            wing(p, s, 1 - 0.45 * k, 22 * k, 0)
        return p

    def lying(f):
        """On its breast, wings half open on the ground."""
        p = {"root": (euler(), v3(0, 0, 0)), "body": (euler(-3, 0, 8), v3(0, -Y + 0.078, 0)), "neck": euler(10, 14), "head": euler(8, 22, 18), "jaw": euler(9)}
        for s, up in (("L", 3), ("R", 11)):
            wing(p, s, 0.42, 66 * 0.42 - 14 + (6 if s == "R" else -2), -4, 4, 0, 0.8)
        tail(p, 0.5, -4)
        legs(p, 1.55, 0, 0.8)
        return p

    def collapse(f, air, n=70):
        if air: # its wings give way, it falls
            fall = smooth(6, 30, f) ** 1.8
            k = smooth(4, 30, f)
            p = fly(f, 13, amp=1 - k, pitch=-34 + 20 * k, roll=22 * np.sin(np.pi * k), at=(0, 0, 0))
            q = lying(f)
            out = blend(k, p, q)
            high = AIR - Y
            out["body"] = (out["body"][0], v3(0, high * (1 - fall) + (-Y + 0.078) * fall + 0.035 * keys(f, (30, 0), (34, 1), (39, 0)), 0))
            return out
        k = keys(f, (6, 0), (16, 0.2), (32, 1), (70, 1))
        out = blend(k, stand(f, 0, 12 * smooth(0, 10, f), smooth(0, 14, f)), lying(f))
        return out

    def sleep(f, air, n=90): # on its feet, head sunk between its shoulders
        b = wave(f, 90)
        p = stand(0, 0, 0, 0.5, 0.25, -36 + b)
        p["neck"] = (euler(-4 + b, 10), v3(0, -0.006, -0.022))
        p["head"] = (euler(62 + b, 26, 12), v3(0, 0, -0.014))
        return p

    def arrive(f, air, n=60): # comes down in a glide, brakes with its wings
        up, brake = keys(f, (0, 1), (26, 0.12), (36, 0)), keys(f, (12, 0), (24, 1), (34, 0.6), (46, 0))
        p = fly(f, 15, amp=0.25 + 0.75 * smooth(12, 24, f), pitch=-10 - 24 * smooth(8, 22, f) - 14 * brake, at=(0, 0.85 * up, -0.35 * up), reach=0.7 * brake, fan=1 + 0.4 * brake,
                mouth=keys(f, (36, 0), (42, 0.9), (50, 0.9), (57, 0)))
        if air:
            return p
        k = smooth(26, 46, f)
        return blend(k, p, stand(f)) if k > 0 else p
    out = {}
    for name, frames, fn in (("Idle", 90, idle), ("Talons", 60, talons), ("Swoop", 66, swoop), ("WingSlap", 50, wing_slap), ("Gust", 60, gust), ("Scream", 64, scream),
                             ("Flinch", 24, flinch), ("Collapse", 70, collapse), ("Arrive", 60, arrive)):
        out[name] = (frames, lambda f, n=None, fn=fn: fn(f, True))
        out["Perch" + name] = (frames, lambda f, n=None, fn=fn: fn(f, False))
    out["Sleep"] = (90, lambda f, n=None: sleep(f, True))
    return out


if __name__ == "__main__":
    r, parts, soft = make()
    build(sys.argv[1], r, parts, clips(r), occluders=soft.distance)
