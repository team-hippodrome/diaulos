"""Chimpanzee (Pan troglodytes): rests on its knuckles, rises to its hind legs to strike and to show off."""
import sys

from kit import *


def rig_(): # standing upright, arms half raised: every joint half way through its reach
    r = Rig()
    r.add("root", None, (0, 0, 0))
    r.add("hips", "root", (0, 0.45, 0))
    r.add("spine1", "hips", (0, 0.54, 0.005))
    r.add("spine2", "spine1", (0, 0.63, 0))
    r.add("chest", "spine2", (0, 0.72, -0.01))
    r.add("neck", "chest", (0, 0.835, 0.0))
    r.add("head", "neck", (0, 0.875, 0.035))
    r.add("jaw", "head", (0, 0.868, 0.060))
    for s, x in (("L", 1), ("R", -1)):
        r.add("shoulder" + s, "chest", (0.135 * x, 0.785, -0.005))
        r.add("elbow" + s, "shoulder" + s, (0.295 * x, 0.625, -0.020))
        r.add("wrist" + s, "elbow" + s, (0.465 * x, 0.470, 0.010))
        r.add("knuckle" + s, "wrist" + s, (0.518 * x, 0.420, 0.018))
        r.add("finger" + s, "knuckle" + s, (0.552 * x, 0.386, 0.023))
        r.add("thumb" + s, "wrist" + s, (0.482 * x, 0.448, 0.040))
        r.add("thigh" + s, "hips", (0.080 * x, 0.42, 0.0))
        r.add("knee" + s, "thigh" + s, (0.110 * x, 0.235, 0.045))
        r.add("ankle" + s, "knee" + s, (0.108 * x, 0.055, -0.015))
        r.add("toe" + s, "ankle" + s, (0.118 * x, 0.022, 0.065))
    return r


SKIN, FACE, HAND = 1, 2, 3


def coat(c):
    """Black hair with a brown shine and a greyer back; bare skin on the face, ears, hands and feet."""
    down = unit(c.flow * 0.8 + v3(0, -0.7, -0.15))
    side = unit(np.cross(down, c.n) + 1e-6)
    lane = (c.p * side).sum(1)
    along = (c.p * down).sum(1)
    # hair: long streaks along the way it lies, each strand shaded on its own
    strand = 0
    for scale, k in ((330, 0.45), (170, 0.35), (70, 0.20)):
        strand = strand + k * noise(np.stack([lane * scale, along * scale * 0.085, c.n[:, 0] * 3], 1), 1.0, scale)
    clump = fbm(np.stack([lane * 34, along * 9, c.n[:, 0] * 2], 1), 1.0, 3, 9)
    hair = mix(v3(0.050, 0.043, 0.041), v3(0.360, 0.300, 0.255), np.clip((strand - 0.33) * 1.9, 0, 1) ** 1.5)
    hair = hair * (0.6 + 0.8 * clump)[:, None]
    grey = smooth(-0.02, -0.10, c.p[:, 2]) * smooth(0.78, 0.55, c.p[:, 1]) * smooth(0.40, 0.50, c.p[:, 1])
    hair = mix(hair, hair * 1.5 + v3(0.05, 0.045, 0.04), grey * 0.7)
    # bare skin
    pores, crease = cells(c.p, 210, 3)[1], fbm(c.p, 38, 4, 5)
    skin = mix(v3(0.300, 0.205, 0.160), v3(0.490, 0.355, 0.280), crease)
    x, y, z = np.abs(c.p[:, 0]), c.p[:, 1], c.p[:, 2]
    muzzle = smooth(0.115, 0.145, z) * c.near(FACE, 0.015)
    skin = mix(skin, v3(0.555, 0.410, 0.325), muzzle * 0.6)
    brow = smooth(0.022, 0.006, np.abs(y - 0.938)) * smooth(0.085, 0.05, x)
    skin = mix(skin, v3(0.215, 0.145, 0.115), brow * 0.6)
    socket = smooth(0.030, 0.014, np.hypot(x - 0.031, (y - 0.915) * 1.2))
    skin = mix(skin, v3(0.200, 0.135, 0.108), socket * 0.75)
    hands = c.near(HAND, 0.012)
    skin = mix(skin, mix(v3(0.120, 0.085, 0.072), v3(0.250, 0.180, 0.150), crease), hands)
    joint = smooth(0.55, 0.85, noise(c.p, (30, 160, 30), 6)) * hands
    skin = skin * (1 - 0.35 * joint)[:, None]
    nostril = smooth(0.0085, 0.004, np.hypot(x - 0.0095, (y - 0.8965) * 1.25)) * (z > 0.12)
    skin = mix(skin, v3(0.05, 0.03, 0.03), nostril)
    lip = 0.868 - 0.09 * x ** 1.4
    mouth = smooth(0.0035, 0.0010, np.abs(y - lip)) * (z > 0.07) * smooth(0.062, 0.052, x)
    skin = mix(skin, v3(0.07, 0.035, 0.03), mouth * c.near(FACE, 0.01))
    # the face's edge, ragged where the hair begins
    ragged = 0.010 * (fbm(c.p, 90, 3, 4) - 0.5) * 2
    d = np.hypot((x) / 0.066, (y - 0.902) / 0.066) + ragged * 9
    bare = smooth(1.10, 0.92, d) * smooth(0.055, 0.075, z + ragged) * (y > 0.80)
    bare = np.maximum(bare, smooth(0.45, 0.75, hands + ragged * 14) * (c.tag == HAND))
    beard = smooth(0.853, 0.840, y) * smooth(0.10, 0.13, z) * smooth(0.45, 0.62, strand)
    colour = mix(hair, skin, bare)
    colour = mix(colour, v3(0.62, 0.58, 0.54), beard * 0.55 * c.near(FACE, 0.02))
    height = (1 - bare) * (0.0065 * strand + 0.005 * clump) + bare * (0.0006 * smooth(0, 0.2, pores) - 0.0012 * joint - 0.0025 * mouth)
    return colour, height


def fluff(p): # uneven outline where the hair is long
    body = smooth(0.12, 0.30, p[:, 1]) * (1 - smooth(0.80, 0.86, p[:, 1]))
    return 0.013 * (fbm(p, (24, 11, 24), 3, 2) - 0.45) * body


def eye_paint(c):
    x = np.sign(c.p[:, 0].mean())
    look = unit(v3(0.10 * x, 0.0, 1.0))
    a = np.linalg.norm(c.n - look, axis=1)
    iris = mix(v3(0.52, 0.27, 0.09), v3(0.25, 0.11, 0.04), smooth(0.25, 0.60, a))
    out = mix(iris, v3(0.30, 0.22, 0.18), smooth(0.62, 0.74, a))
    out = mix(v3(0.008, 0.006, 0.006), out, smooth(0.24, 0.31, a))
    shine = np.linalg.norm(c.n - unit(v3(0.28, 0.35, 0.9)), axis=1)
    return mix(v3(0.95, 0.96, 1.0), out, smooth(0.08, 0.17, shine)), None


def nail_paint(c):
    return mix(v3(0.10, 0.075, 0.065), v3(0.30, 0.235, 0.20), smooth(0.2, 1.0, c.v)), None


def make():
    r = rig_()
    b = Soft(r)
    b.ball((0, 0.470, -0.005), (0.122, 0.105, 0.105), "hips", 0.05)
    b.ball((0, 0.555, 0.030), (0.130, 0.110, 0.112), "spine1", 0.06)
    b.ball((0, 0.655, 0.012), (0.137, 0.115, 0.108), "spine2", 0.06)
    b.ball((0, 0.745, -0.012), (0.152, 0.100, 0.098), "chest", 0.05)
    b.cone((0, 0.80, -0.03), (0, 0.885, 0.000), 0.088, 0.060, "neck", 0.05)
    # the skull is low, the brow a bar, the muzzle long and round
    b.ball((0, 0.930, 0.012), (0.070, 0.066, 0.078), "head", 0.02)
    b.cone((-0.036, 0.936, 0.075), (0.036, 0.936, 0.075), 0.0185, 0.0185, "head", 0.018, FACE)
    b.ball((0, 0.902, 0.062), (0.050, 0.040, 0.046), "head", 0.02, FACE)
    b.ball((0, 0.8905, 0.108), (0.044, 0.030, 0.040), "head", 0.022, FACE)
    b.ball((0, 0.898, 0.131), (0.0195, 0.010, 0.012), "head", 0.014, FACE)
    b.ball((0, 0.856, 0.098), (0.040, 0.021, 0.042), "jaw", 0.012, FACE)
    b.cone((-0.026, 0.862, 0.045), (0.026, 0.862, 0.045), 0.032, 0.032, "jaw", 0.02)
    for s, x in (("L", 1), ("R", -1)):
        b.ball((0.031 * x, 0.915, 0.092), 0.0150, "head", -0.008, FACE)
        b.ball((0.050 * x, 0.904, 0.062), (0.018, 0.020, 0.022), "head", 0.02, FACE)
        S, E, W, K, F = (r[n + s] for n in ("shoulder", "elbow", "wrist", "knuckle", "finger"))
        b.ball(S + v3(-0.012 * x, -0.005, 0), (0.072, 0.075, 0.070), "shoulder" + s, 0.05)
        b.cone(S, E, 0.066, 0.052, "shoulder" + s, 0.04)
        b.cone(E, mix(E, W, 0.4), 0.052, 0.054, "elbow" + s, 0.03)
        b.cone(mix(E, W, 0.4), W, 0.054, 0.031, "elbow" + s, 0.03)
        flat = (unit(v3(0.7 * x, 0.7, 0)), 0.62)
        hand = unit(K - W)
        b.cone(W + v3(0, 0.004, 0), K, 0.029, 0.034, "wrist" + s, 0.02, HAND, flat)
        for i in range(4):
            o, long = v3(0, 0, (i - 1.5) * 0.0175), 1.5 - abs(i - 1.5)
            b.cone(K + o, F + o * 1.05 + hand * 0.004 * long, 0.0112, 0.0105, "knuckle" + s, 0.004, HAND)
            b.cone(F + o * 1.05 + hand * 0.004 * long, F + o * 1.1 + hand * (0.042 + 0.009 * long), 0.0104, 0.0078, "finger" + s, 0.003, HAND)
        T = r["thumb" + s]
        b.cone(W + hand * 0.012 + v3(0, 0, 0.012), T, 0.016, 0.0115, "wrist" + s, 0.012, HAND)
        b.cone(T, T + hand * 0.030 + v3(-0.006 * x, -0.006, 0.014), 0.0112, 0.0080, "thumb" + s, 0.006, HAND)
        H, N, A, O = (r[n + s] for n in ("thigh", "knee", "ankle", "toe"))
        b.cone(H + v3(0.012 * x, 0.02, 0), N, 0.084, 0.055, "thigh" + s, 0.05)
        b.cone(N, mix(N, A, 0.35), 0.053, 0.052, "knee" + s, 0.03)
        b.cone(mix(N, A, 0.35), A, 0.052, 0.029, "knee" + s, 0.03)
        flat = (UP, 0.72)
        b.cone(A + v3(0, -0.022, -0.030), O + v3(0, 0.004, -0.008), 0.027, 0.029, "ankle" + s, 0.02, HAND, flat)
        for i in range(4):
            o = v3((i - 1.2) * 0.0145 * x, -0.002, -0.004 * i)
            b.cone(O + o, O + o + v3(0.003 * x * (i - 1), -0.005, 0.042 - 0.003 * i), 0.0105, 0.0080, "toe" + s, 0.005, HAND)
        b.cone(A + v3(-0.012 * x, -0.030, 0.012), A + v3(-0.052 * x, -0.040, 0.050), 0.0155, 0.0105, "ankle" + s, 0.010, HAND)
    parts = [b.part("body", coat, 11200, cell=0.0062, softness=0.018, displace=fluff)]
    for s, x in (("L", 1), ("R", -1)):
        parts.append(sphere(r, "eye" + s, (0.0305 * x, 0.9145, 0.0865), 0.0125, "head", eye_paint, 8, density=2.5))

        def ear(u, v, x=x):
            a, k = u * 2 * np.pi, v
            w, h = 0.030 * k, 0.037 * k
            cup = 0.010 * k ** 2 - 0.006 * smooth(0.75, 1.0, k)
            out, back = unit(v3(0.72 * x, 0, 0.45)), unit(v3(0.55 * x, 0, -0.85))
            return v3(0.071 * x, 0.917, 0.020) + np.outer(np.cos(a) * w + 0.022, back) * 1.0 + np.outer(np.sin(a) * h, UP) + np.outer(cup, out)

        def ear_paint(c):
            ridge = np.abs(np.sin(c.v * 8 + np.sin(c.u * 6.28) * 1.2))
            base = mix(v3(0.19, 0.125, 0.10), v3(0.42, 0.29, 0.235), ridge * 0.6 + 0.4 * fbm(c.p, 60, 3))
            return mix(base, v3(0.10, 0.065, 0.055), smooth(0.35, 0.1, c.v)), 0.0015 * ridge
        parts.append(sheet(r, "ear" + s, ear, 16, 6, "head", ear_paint, thick=0.006, density=1.3))
    # teeth, seen when the mouth opens
    for bone, y, d in (("head", 0.8685, -1), ("jaw", 0.8655, 1)):
        for i in range(9):
            a = (i - 4) / 4
            size = 0.0058 if abs(i - 4) != 2 else 0.0068
            tall = 0.0065 if abs(i - 4) != 2 else 0.014
            p0 = v3(0.030 * np.sin(a * 1.25), y, 0.094 + 0.036 * np.cos(a * 1.25))
            t = np.linspace(0, 1, 3)
            parts.append(tube(r, f"tooth{bone}{i}", [p0 + UP * d * tall * k for k in t], size * (1 - 0.65 * t ** 2), bone,
                              lambda c: (mix(v3(0.80, 0.74, 0.58), v3(0.93, 0.90, 0.80), c.u), None), 5, density=0.8))
    parts.append(sheet(r, "gums", lambda u, v: np.stack([(u - 0.5) * 0.068, 0.867 + 0 * u, 0.060 + v * 0.068 * np.sqrt(np.maximum(1 - (2 * u - 1) ** 2 * 0.7, 0))], 1), 6, 4,
                       "jaw", lambda c: (mix(v3(0.30, 0.10, 0.095), v3(0.50, 0.22, 0.20), c.v), None), double=True, density=0.8))
    return r, parts, b


ARMS = [("shoulder", "elbow", "wrist"), ("thigh", "knee", "ankle")]


def clips(r):
    def stand(pose, hands, feet, bend=None):
        """hands, feet: {side: target}; a hand without one hangs as the pose says."""
        for s, x in (("L", 1), ("R", -1)):
            if s in feet:
                r.reach(pose, "thigh" + s, "knee" + s, "ankle" + s, feet[s], v3(0.45 * x, 0, 1))
                turned(r, pose, "ankle" + s, euler(0, 14 * x))
            if s in hands:
                r.reach(pose, "shoulder" + s, "elbow" + s, "wrist" + s, hands[s], (bend or v3(0.8 * x, 0.1, -0.7)) if bend is None else bend(x))
        return pose

    def fist(pose, s, k=1.0):
        x = 1 if s == "L" else -1
        pose["knuckle" + s] = quat((0, 0, 1), -80 * k * x)
        pose["finger" + s] = quat((0, 0, 1), -95 * k * x)
        pose["thumb" + s] = quat((0, 0, 1), -40 * k * x)

    def knuckles(pose, s):
        """The hand upright on the ground, its weight on the middle bones of the bent fingers."""
        x = 1 if s == "L" else -1
        turned(r, pose, "wrist" + s, qmul(quat((0, 1, 0), -72 * x), quat((0, 0, 1), -43 * x)))
        pose["knuckle" + s] = quat((0, 0, 1), -68 * x)
        pose["finger" + s] = quat((0, 0, 1), -100 * x)
        pose["thumb" + s] = quat((0, 0, 1), -25 * x)

    GROUND = {"L": v3(0.20, 0.100, 0.300), "R": v3(-0.20, 0.100, 0.300)}
    SOLES = {"L": v3(0.115, 0.055, -0.10), "R": v3(-0.115, 0.055, -0.10)}

    def quad(f=0, dy=0.0, dz=0.0, nod=0.0, turn=0.0, hands=None, feet=None, pitch=54):
        """On all fours."""
        p = {"root": (euler(), v3(0, 0, 0)), "hips": (euler(pitch), v3(0, -0.075 + dy, -0.155 + dz)), "spine1": euler(3), "spine2": euler(4), "chest": euler(4),
             "neck": euler(-30 + nod * 0.4, turn * 0.4), "head": euler(-30 + nod * 0.6, turn * 0.6)}
        stand(p, hands or GROUND, feet or SOLES)
        for s in "LR":
            knuckles(p, s)
        return p

    def upright(lean=6.0, turn=0.0, drop=0.03, nod=0.0, dz=-0.03):
        p = {"hips": (euler(lean + 6, turn * 0.3), v3(0, -drop, dz)), "spine1": euler(2, turn * 0.25), "spine2": euler(2, turn * 0.25), "chest": euler(2, turn * 0.2),
             "neck": euler(-6 - lean * 0.4 + nod * 0.5, -turn * 0.5), "head": euler(-6 - lean * 0.4 + nod * 0.5, -turn * 0.4)}
        return stand(p, {}, SOLES)

    def idle(f, n=100):
        breath = wave(f, 50)
        look = keys(f, (0, 0), (22, 0), (34, 1), (50, 1), (62, -0.8), (80, -0.8), (94, 0), (100, 0))
        p = quad(dy=0.004 * breath, nod=2 * wave(f, 50, 0.2) + 3 * abs(look), turn=22 * look)
        p["jaw"] = euler(1.5 + 1.5 * wave(f, 25) * smooth(0.6, 1, abs(look)))
        return p

    def swing(f, n=54): # rises, winds up and brings both fists down
        up = keys(f, (0, 0), (15, 1), (32, 1), (52, 0))
        wind = keys(f, (6, 0), (18, 1), (22, 1), (27, 0))
        hit = keys(f, (21, 0), (27, 1), (33, 1), (46, 0))
        a = quad()
        b = upright(lean=2 - 12 * wind + 30 * hit, drop=0.03 + 0.05 * hit, nod=-6 * wind, dz=0.03 * hit)
        rest = {"L": v3(0.24, 0.50, 0.16), "R": v3(-0.24, 0.50, 0.16)}
        high = {"L": v3(0.13, 1.13, -0.04), "R": v3(-0.13, 1.13, -0.04)}
        low = {"L": v3(0.07, 0.42, 0.42), "R": v3(-0.07, 0.42, 0.42)}
        hands = {s: rest[s] * (1 - wind) * (1 - hit) + high[s] * wind * (1 - hit) + low[s] * hit for s in "LR"}
        for s in "LR":
            hands[s] = hands[s] + v3(0, 0, 0.12 * np.sin(np.pi * hit) * (wind > 0))
        stand(b, hands, {}, lambda x: v3(1.0 * x, -0.1, -0.2))
        for s in "LR":
            fist(b, s)
        b["jaw"] = euler(22 * smooth(0.3, 1, wind + hit))
        return blend(up, a, b)

    def slap(f, n=46): # a wide backhanded blow with the right hand, standing half up
        up = keys(f, (0, 0), (12, 1), (28, 1), (44, 0))
        wind, hit = keys(f, (4, 0), (15, 1), (19, 1), (24, 0)), keys(f, (18, 0), (24, 1), (29, 1), (40, 0))
        b = upright(lean=20, turn=-34 * wind + 40 * hit, drop=0.07, dz=0.02 + 0.05 * hit)
        rot, pos = r.solve(b)
        hand = v3(-0.24, 0.45, 0.18) * (1 - wind) * (1 - hit) + v3(-0.42, 0.70, -0.12) * wind * (1 - hit) + v3(0.10, 0.66, 0.46) * hit
        stand(b, {"R": hand + v3(-0.10, 0, 0.10) * np.sin(np.pi * hit), "L": v3(0.22, 0.30, 0.22)}, {}, lambda x: v3(1.0 * x, -0.3, -0.3))
        b["jaw"] = euler(12 * hit)
        fist(b, "L", 0.8)
        b["knuckleR"], b["fingerR"] = quat((0, 0, 1), 12), quat((0, 0, 1), 16)
        return blend(up, quad(), b)

    def display(f, n=78): # stands, beats its chest and hoots
        up = keys(f, (0, 0), (16, 1), (60, 1), (77, 0))
        beat = keys(f, (14, 0), (18, 1), (50, 1), (56, 0))
        call = keys(f, (18, 0), (26, 1), (48, 1), (58, 0))
        b = upright(lean=-4 - 5 * call, turn=5 * wave(f, 10) * beat, drop=0.02, nod=-16 * call)
        hands = {}
        for s, x, ph in (("L", 1, 0.0), ("R", -1, 0.5)):
            tap = 0.5 + 0.5 * wave(f, 10, ph)
            hands[s] = mix(v3(0.27 * x, 0.52, 0.14), v3(0.06 * x + 0.10 * x * tap, 0.70 + 0.03 * tap, 0.155 + 0.13 * tap), beat)
        stand(b, hands, {}, lambda x: v3(1.0 * x, -0.15, 0.0))
        for s in "LR":
            fist(b, s, 0.9)
        b["jaw"] = euler((20 + 6 * wave(f, 6)) * call)
        return blend(up, quad(), b)

    def rush(f, n=60): # gallops on its knuckles into the target and back
        go = keys(f, (4, 0), (30, 1), (34, 1), (58, 0))
        run = smooth(0, 6, f) * (1 - smooth(52, 59, f))
        phase = f / 13
        hands, feet = {}, {}
        for s, ph in (("L", 0.0), ("R", 0.12)):
            for d, at, q in ((hands, GROUND, 0.0), (feet, SOLES, 0.45)):
                t = 2 * np.pi * (phase + ph + q)
                d[s] = at[s] + run * v3(0, 0.085 * max(np.sin(t), 0), -0.13 * np.cos(t))
        p = quad(dy=0.02 * run * np.sin(2 * np.pi * (phase + 0.3)), dz=0, nod=6 * run, hands=hands, feet=feet, pitch=54 + 7 * run * np.sin(2 * np.pi * phase))
        q, t = p["root"]
        p["root"] = (q, t + v3(0, 0, 0.75 * go))
        p["jaw"] = euler(20 * keys(f, (20, 0), (30, 1), (36, 0)))
        return p

    def bite(f, n=46):
        back, hit = keys(f, (0, 0), (15, 1), (20, 1), (27, 0)), keys(f, (21, 0), (27, 1), (31, 1), (44, 0))
        p = quad(dy=-0.02 * back, dz=-0.07 * back + 0.12 * hit, nod=-14 * back + 10 * hit)
        p["jaw"] = euler(34 * keys(f, (9, 0), (19, 1), (25, 1), (28, 0)))
        return p

    def flinch(f, n=24):
        k = keys(f, (0, 0), (4, 1), (9, 0.8), (23, 0))
        p = quad(dy=-0.03 * k, dz=-0.07 * k, nod=26 * k, turn=-24 * k)
        p["jaw"] = euler(14 * k)
        p["root"] = (euler(0, 0, 5 * k), v3(0, 0, 0))
        return p

    def collapse(f, n=66):
        sag, k = keys(f, (0, 0), (10, 1), (18, 1)), keys(f, (13, 0), (33, 1), (66, 1))
        bounce = keys(f, (32, 0), (36, 1), (42, 0))
        a = quad(dy=-0.05 * sag, nod=20 * sag)
        b = {"root": (euler(0, 0, 84), v3(0.30, 0.115 + 0.012 * bounce, 0.03)), "hips": (euler(20), v3(0, 0, 0)), "spine1": euler(8), "spine2": euler(8), "chest": euler(8),
             "neck": euler(10, 0, 8), "head": euler(8, 0, 10), "jaw": euler(12)}
        for s, x in (("L", 1), ("R", -1)):
            b["shoulder" + s] = qmul(euler(-55 if s == "L" else -30), quat((0, 0, 1), -48 * x))
            b["elbow" + s] = euler(-35)
            b["thigh" + s] = euler(-55 if s == "L" else -35, 0, 4 * x)
            b["knee" + s] = euler(60)
            fist(b, s, 0.35)
        b["thighL"] = euler(-60, 0, -16)
        return blend(k, a, b)

    def sit(f=0, breath=0.0):
        p = {"hips": (euler(24 + breath), v3(0, -0.335, -0.06)), "spine1": euler(10), "spine2": euler(10), "chest": euler(8 + breath), "neck": euler(14), "head": euler(20 + breath)}
        stand(p, {}, {"L": v3(0.17, 0.055, 0.13), "R": v3(-0.17, 0.055, 0.13)})
        stand(p, {"L": v3(-0.02, 0.33, 0.20), "R": v3(0.02, 0.30, 0.225)}, {}, lambda x: v3(1.0 * x, -0.4, 0.1))
        for s in "LR":
            fist(p, s, 0.45)
        return p

    def sleep(f, n=90): # sits with its arms on its knees, head sunk
        return sit(f, 1.6 * wave(f, 90))

    def think(f, n=60): # sits up and scratches its head
        up = keys(f, (0, 0), (16, 1), (44, 1), (59, 0))
        b = upright(lean=4, turn=10, drop=0.05, nod=10)
        scratch = wave(f, 7) * keys(f, (15, 0), (20, 1), (40, 1), (44, 0))
        stand(b, {"R": v3(-0.10, 0.99 + 0.018 * scratch, 0.035), "L": v3(0.24, 0.42, 0.12)}, {}, lambda x: v3(1.0 * x, 0.1, 0.1))
        fist(b, "R", 0.45)
        fist(b, "L", 0.5)
        return blend(up, quad(), b)

    def arrive(f, n=52): # drops in, lands crouching, shows its teeth
        fall = 1 - smooth(0, 11, f) if f < 11 else 0
        crouch = keys(f, (8, 0), (13, 1), (26, 0))
        p = quad(dy=-0.07 * crouch, nod=8 * crouch)
        q, t = p["root"]
        p["root"] = (q, t + v3(0, 0.9 * fall, 0))
        p["jaw"] = euler(30 * keys(f, (20, 0), (30, 1), (40, 1), (50, 0)))
        p["head"] = qmul(p["head"], euler(-10 * keys(f, (20, 0), (30, 1), (40, 1), (50, 0))))
        return p
    return {"Idle": (100, idle), "Swing": (54, swing), "Slap": (46, slap), "Display": (78, display), "Rush": (60, rush), "Bite": (46, bite), "Flinch": (24, flinch),
            "Collapse": (66, collapse), "Sleep": (90, sleep), "Think": (60, think), "Arrive": (52, arrive)}


if __name__ == "__main__":
    r, parts, soft = make()
    build(sys.argv[1], r, parts, clips(r), occluders=soft.distance)
