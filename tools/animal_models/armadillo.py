"""Southern three-banded armadillo (Tolypeutes matacus): walks on the tips of its front claws, rolls into a closed ball."""
import sys

from scipy.spatial import cKDTree

from kit import *

BONE = v3(0.56, 0.47, 0.36)


def rig_():
    r = Rig()
    r.add("root", None, (0, 0, 0))
    r.add("hips", "root", (0, 0.40, -0.24))
    r.add("spine1", "hips", (0, 0.44, -0.08))
    r.add("spine2", "spine1", (0, 0.45, 0.06))
    r.add("chest", "spine2", (0, 0.42, 0.20))
    r.add("neck", "chest", (0, 0.36, 0.42))
    r.add("head", "neck", (0, 0.335, 0.55))
    r.add("jaw", "head", (0, 0.285, 0.60))
    for s, x in (("L", 1), ("R", -1)):
        r.add("ear" + s, "head", (0.065 * x, 0.40, 0.56))
        r.add("shoulder" + s, "chest", (0.15 * x, 0.30, 0.27))
        r.add("elbow" + s, "shoulder" + s, (0.19 * x, 0.19, 0.24))
        r.add("wrist" + s, "elbow" + s, (0.175 * x, 0.085, 0.29))
        r.add("fingers" + s, "wrist" + s, (0.17 * x, 0.045, 0.31))
        r.add("thigh" + s, "hips", (0.14 * x, 0.30, -0.24))
        r.add("knee" + s, "thigh" + s, (0.20 * x, 0.19, -0.17))
        r.add("ankle" + s, "knee" + s, (0.18 * x, 0.06, -0.27))
        r.add("toes" + s, "ankle" + s, (0.18 * x, 0.02, -0.19))
    r.add("tail1", "hips", (0, 0.30, -0.55))
    r.add("tail2", "tail1", (0, 0.24, -0.63))
    r.add("ball", "root", (0, 0.36, 0))
    return r


def skin(c):
    """Leathery skin, bristly below; darker, scaly legs; pale snout."""
    base = mix(v3(0.50, 0.38, 0.30), v3(0.62, 0.50, 0.41), fbm(c.p, 9, 4))
    legs = c.near(1, 0.03)
    d, edge, r = cells(c.p, 42, 3)
    scale = smooth(0.0, 0.16, edge)
    base = mix(base, v3(0.36, 0.28, 0.22) * (0.75 + 0.5 * r[:, None]), legs * 0.75)
    head = c.near(2, 0.03)
    base = mix(base, v3(0.55, 0.43, 0.35), head * 0.6)
    nose = smooth(0.80, 0.87, c.p[:, 2])
    base = mix(base, v3(0.42, 0.27, 0.25), nose)
    inner = c.near(3, 0.02)
    base = mix(base, v3(0.66, 0.44, 0.38), inner * 0.7)
    folds = np.sin((c.p[:, 2] * 1.0 + 0.3 * fbm(c.p, 6, 2)) * 150) * 0.5 + 0.5
    below = smooth(0.36, 0.27, c.p[:, 1]) * (1 - legs) * (1 - head)
    hair = noise(c.p + c.flow * 0.0, (260, 60, 60), 5)
    base = mix(base, v3(0.74, 0.66, 0.55), below * smooth(0.55, 0.8, hair) * 0.75)
    rough = scale * (0.004 * legs + 0.0015) + folds * 0.0015 * (1 - legs) + 0.001 * hair
    # eye rims
    for x in (-1, 1):
        d2 = np.linalg.norm(c.p - v3(0.075 * x, 0.355, 0.655), axis=1)
        base = mix(base, v3(0.12, 0.08, 0.07), smooth(0.04, 0.022, d2) * 0.85)
        n = np.linalg.norm(c.p - v3(0.018 * x, 0.282, 0.876), axis=1)
        base = mix(base, v3(0.08, 0.04, 0.04), smooth(0.013, 0.008, n))
    mouth = smooth(0.006, 0.0, np.abs(c.p[:, 1] - (0.272 + 0.03 * smooth(0.86, 0.62, c.p[:, 2]) * -0.2))) * smooth(0.66, 0.70, c.p[:, 2])
    base = mix(base, v3(0.15, 0.08, 0.07), mouth * head * 0.8)
    return base, rough


def scutes(per_u, per_v, tone=0.0, rows=False):
    """Bony plates: rosettes on the two shields; rows: the oblong ones of a movable band."""
    def paint(c):
        if rows:
            n = np.floor(c.u * per_u)
            fu = np.abs(c.u * per_u - n - 0.5)
            r = _r(n)
            edge = 0.5 - fu
            long_ = smooth(0.0, 0.1, edge) * smooth(0.0, 0.06, 1 - c.v) * smooth(0.0, 0.05, c.v)
            bump = 0.012 * long_
            stripe = c.v
        else:
            u, v = c.u * per_u, c.v * per_v
            edge, r = hexes(u, v)
            bump = 0.012 * smooth(0.0, 0.2, edge)
            d, e2, r2 = cells(np.stack([u, v, np.zeros_like(u)], 1), 2.6, 8)
            bump = bump - 0.004 * smooth(0.10, 0.0, e2) * smooth(0.05, 0.2, edge)
            stripe = c.v
        wear = fbm(c.p, 7, 4, 2)
        base = mix(v3(0.33, 0.245, 0.165), v3(0.60, 0.475, 0.33), np.clip(0.15 + 0.5 * r + 0.55 * (wear - 0.4), 0, 1))
        base = mix(v3(0.17, 0.115, 0.075), base, smooth(0.0, 0.11, edge))
        base = mix(base, v3(0.72, 0.60, 0.43), smooth(0.60, 0.75, noise(c.p, 55, 4)) * 0.3)
        low = smooth(0.34, 0.16, c.p[:, 1])
        base = mix(base, v3(0.66, 0.54, 0.38), low * 0.5)
        base = mix(base, base * 0.7, (stripe > 0.94) * 0.6)
        base = mix(base, v3(0.30, 0.20, 0.16), c.inside)
        return base + tone, bump * (1 - c.inside)
    return paint


def _r(n):
    return _hash_like(n)


def _hash_like(n):
    x = np.sin(n * 127.1 + 3.7) * 43758.5453
    return x - np.floor(x)


def claw_paint(c):
    return mix(v3(0.40, 0.32, 0.24), v3(0.80, 0.72, 0.58), smooth(0.1, 0.9, c.u)), None


def eye_paint(c):
    glint = np.linalg.norm(c.n - unit(v3(np.sign(c.p[:, 0].mean()) * 0.6, 0.65, 0.5)), axis=1)
    return mix(v3(0.045, 0.028, 0.022), v3(0.9, 0.93, 1.0), smooth(0.30, 0.2, glint)), None


def shell_profile(z):
    """The carapace seen from the side and from the front: half width and top at a place along the body."""
    s = np.clip((z + 0.03) / 0.56, -1, 1)
    return np.sqrt(np.maximum(1 - np.abs(s) ** 2.4, 0))


def shell_surface(z0, z1, lift=0.0, flare=0.0):
    """u: from the left rim over the back to the right rim; v: along the body from z0 to z1."""
    def f(u, v):
        z = z0 + (z1 - z0) * v
        r = shell_profile(z)
        a = (u - 0.5) * np.radians(238)
        w = (0.335 + lift) * r + 0.015
        h = (0.40 + lift) * r + 0.015
        x = np.sin(a) * w * (1 + flare * np.abs(u - 0.5) ** 3)
        y = 0.30 + np.where(np.cos(a) > 0, np.cos(a) * h, np.cos(a) * h * 0.55)
        return np.stack([x, y, z + 0 * u], 1)
    return f


def make():
    r = rig_()
    b = Soft(r)
    b.ball((0, 0.36, -0.26), (0.235, 0.23, 0.24), "hips", 0.05)
    b.ball((0, 0.38, -0.08), (0.24, 0.235, 0.18), "spine1", 0.05)
    b.ball((0, 0.38, 0.06), (0.235, 0.23, 0.18), "spine2", 0.05)
    b.ball((0, 0.35, 0.22), (0.21, 0.21, 0.20), "chest", 0.05)
    b.cone((0, 0.34, 0.32), (0, 0.335, 0.53), 0.115, 0.088, "neck", 0.05)
    b.ball((0, 0.340, 0.585), (0.092, 0.082, 0.112), "head", 0.03, 2)
    b.cone((0, 0.325, 0.63), (0, 0.290, 0.850), 0.066, 0.026, "head", 0.035, 2)
    b.ball((0, 0.286, 0.868), (0.025, 0.021, 0.018), "head", 0.012, 2)
    b.cone((0, 0.278, 0.60), (0, 0.266, 0.80), 0.046, 0.016, "jaw", 0.02, 2)
    for s, x in (("L", 1), ("R", -1)):
        b.ball((0.062 * x, 0.352, 0.655), 0.022, "head", 0.02, 2)
        b.cone(r["shoulder" + s] + v3(-0.03 * x, 0.02, 0), r["elbow" + s], 0.085, 0.055, "shoulder" + s, 0.05, 1)
        b.cone(r["elbow" + s], r["wrist" + s], 0.052, 0.036, "elbow" + s, 0.03, 1)
        b.cone(r["wrist" + s], r["fingers" + s] + v3(0, 0.005, 0.02), 0.037, 0.030, "wrist" + s, 0.02, 1)
        b.cone(r["thigh" + s] + v3(-0.02 * x, 0, 0), r["knee" + s], 0.105, 0.072, "thigh" + s, 0.05, 1)
        b.cone(r["knee" + s], r["ankle" + s], 0.066, 0.040, "knee" + s, 0.03, 1)
        b.cone(r["ankle" + s] + v3(0, -0.012, -0.015), r["toes" + s], 0.040, 0.026, "ankle" + s, 0.02, 1)
        for i in range(5):
            o = v3((i - 2) * 0.015, 0, 0.008 - abs(i - 2) * 0.007)
            b.cone(r["toes" + s] + o * 0.8, r["toes" + s] + o + v3(0, -0.002, 0.028), 0.014, 0.011, "toes" + s, 0.008, 1)
    parts = [b.part("body", skin, 2300, cell=0.0085, softness=0.022, density=1.0)]
    # ears: long, leathery and cupped forward
    for s, x in (("L", 1), ("R", -1)):
        def ear(u, v, x=x):
            a = (u - 0.5) * 2
            w = 0.042 * np.sin(np.pi * np.clip(v * 0.80 + 0.16, 0, 1)) ** 0.8
            c = v3(0.062 * x, 0.395, 0.565) + np.outer(v, v3(0.040 * x, 0.150, -0.055))
            return c + np.outer(a * w, unit(v3(0.72, -0.12 * x, 0.55 * -x))) + np.outer((a * a - 1) * w * 0.55, unit(v3(-0.25 * x, 0.2, -1.0)))

        def ear_paint(c):
            back = mix(v3(0.40, 0.29, 0.23), v3(0.52, 0.39, 0.31), fbm(c.p, 30, 3))
            front = mix(v3(0.72, 0.47, 0.41), v3(0.52, 0.34, 0.29), smooth(0.25, 0.0, np.minimum(c.u, 1 - c.u)))
            d, e, _ = cells(c.p, 60, 2)
            return mix(back, front, c.inside if x > 0 else 1 - c.inside), 0.002 * smooth(0, 0.2, e)
        parts.append(sheet(r, "ear" + s, ear, 4, 5, "ear" + s, ear_paint, thick=0.006, density=1.2))
        parts.append(sphere(r, "eye" + s, (0.076 * x, 0.356, 0.660), 0.0165, "head", eye_paint, 5, density=2.0))
        # three long digging claws and two small ones: the armadillo stands on their tips
        for i, (off, length, rad) in enumerate(((-0.024, 0.045, 0.007), (-0.010, 0.075, 0.011), (0.007, 0.085, 0.012), (0.023, 0.055, 0.008))):
            p0 = r["fingers" + s] + v3(off * x, -0.005, 0.018)
            t = np.linspace(0, 1, 4)
            pts = [p0 + v3(0, -0.045 * k ** 1.3 * length / 0.085, length * 0.62 * (k - 0.25 * k * k)) for k in t]
            parts.append(tube(r, f"claw{s}{i}", pts, rad * (1 - t ** 1.6) + 0.0008, "fingers" + s, claw_paint, 4, density=0.9))
        for i in range(5):
            o = v3((i - 2) * 0.016, -0.005, 0.034 - abs(i - 2) * 0.008)
            t = np.linspace(0, 1, 3)
            pts = [r["toes" + s] + o + v3(0, -0.012 * k * k, 0.030 * k) for k in t]
            parts.append(tube(r, f"nail{s}{i}", pts, 0.0085 * (1 - t ** 2) + 0.0008, "toes" + s, claw_paint, 3, density=0.8))
    # the head shield
    def cap(u, v):
        a = (u - 0.5) * 2
        z = 0.475 + 0.275 * v
        w = 0.092 * np.sin(np.pi * (0.24 + 0.66 * (1 - v))) ** 0.9 * (1 - 0.35 * v)
        top = 0.436 - 0.32 * np.maximum(v - 0.35, 0) ** 1.35 * 0.55 - 0.05 * np.maximum(0.25 - v, 0)
        return np.stack([a * w, top - 0.032 * a * a * (1 - 0.4 * v), z], 1)
    parts.append(sheet(r, "headshield", cap, 6, 7, "head", scutes(7, 11), thick=0.010, inner=False, density=1.2, away=(0, 0.3, 0.6)))
    # carapace: a shield over the shoulders, three movable bands, a shield over the rump
    vs = 1 - (1 - np.linspace(0, 1, 13)) ** 1.0
    parts.append(sheet(r, "front", shell_surface(0.140, 0.515, 0.0, 0.10), 20, 9, "chest", scutes(27, 14), thick=0.016, inner=False, density=1.1, away=(0, 0.3, 0),
                       vs=np.sin(np.linspace(0, np.pi / 2, 10))))
    parts.append(sheet(r, "rear", shell_surface(-0.130, -0.572, 0.0, 0.10), 20, 10, "hips", scutes(27, 16), thick=0.016, inner=False, density=1.1, away=(0, 0.3, 0),
                       vs=np.sin(np.linspace(0, np.pi / 2, 11))))
    for i, (z0, z1, w) in enumerate(((0.165, 0.052, {"chest": 0.45, "spine2": 0.55}), (0.075, -0.035, {"spine2": 0.6, "spine1": 0.4}),
                                     (-0.012, -0.150, {"spine1": 0.6, "hips": 0.4}))):
        parts.append(sheet(r, f"band{i}", shell_surface(z0, z1, 0.007 + 0.004 * (i % 2), 0.10), 20, 2, lambda u, v, p, w=w: w,
                           scutes(30, 1, rows=True), thick=0.010, inner=False, density=1.1, away=(0, 0.3, 0)))
    # the short wedge of a tail
    t = np.linspace(0, 1, 5)
    pts = [v3(0, 0.30, -0.53) + (v3(0, 0.185, -0.68) - v3(0, 0.30, -0.53)) * k for k in t]
    parts.append(tube(r, "tail", pts, 0.052 * (1 - t ** 1.8) + 0.004, ["tail1"] * 3 + ["tail2"] * 2, scutes(9, 9), 7, squash=0.62))
    # the closed ball: the same plates, with head shield and tail side by side in the seam
    def ball(lat0, lat1):
        def f(u, v):
            a, h = u * 2 * np.pi, np.radians(lat0 + (lat1 - lat0) * v)
            rad = 0.345
            x = np.sin(h) * rad * 1.02
            q = np.cos(h) * rad
            return v3(0, 0.36, 0) + np.stack([x, np.cos(a) * q, np.sin(a) * q], 1)
        return f

    def ball_paint(c):
        a, h = np.arctan2(c.p[:, 2], c.p[:, 1] - 0.36), c.p[:, 0] / 0.352
        deg = np.degrees(a)
        band = np.abs(deg) < 27
        k = np.floor((deg + 27) / 18)
        fb = (deg + 27) / 18 - k
        lat = np.degrees(np.arcsin(np.clip(h, -1, 1)))
        n = np.floor(lat / 6)
        eb = 0.5 - np.abs(lat / 6 - n - 0.5)
        lift = np.where(band, 0.012 * smooth(0, 0.1, eb) * smooth(0, 0.08, fb) * smooth(0, 0.08, 1 - fb), 0)
        # rosettes: points spread evenly over the ball, each plate the area nearest to its point
        i = np.arange(760) + 0.5
        y, turn = 1 - 2 * i / 760, i * np.pi * (3 - np.sqrt(5))
        points = np.stack([y, np.cos(turn) * np.sqrt(1 - y * y), np.sin(turn) * np.sqrt(1 - y * y)], 1)
        d, who = cKDTree(points).query(unit(c.p - v3(0, 0.36, 0)), k=2)
        e, r1 = np.clip((d[:, 1] - d[:, 0]) * 6, 0, 0.5), _hash_like(who[:, 0])
        lift = np.where(band, lift, 0.012 * smooth(0, 0.2, e))
        edge = np.where(band, np.minimum(eb, fb * 3), e)
        rnd = np.where(band, _hash_like(n * 3 + k), r1)
        wear = fbm(c.p, 7, 4, 2)
        base = mix(v3(0.33, 0.245, 0.165), v3(0.60, 0.475, 0.33), np.clip(0.15 + 0.5 * rnd + 0.55 * (wear - 0.4), 0, 1))
        base = mix(v3(0.17, 0.115, 0.075), base, smooth(0.0, 0.11, edge))
        seam = np.abs(np.abs(deg) - 180) * np.cos(np.radians(lat))
        base = mix(v3(0.08, 0.05, 0.04), base, smooth(0.6, 3.0, seam))
        return base, lift - 0.02 * smooth(3.0, 0.5, seam)
    parts.append(sheet(r, "ball", ball(-90, 90), 24, 14, "ball", ball_paint, mesh="ShellBall", density=1.1, away=(0, 0.36, 0)))

    def plug(u, v): # the head shield and the tail, wedged into the opening
        a = (u - 0.5) * 2
        s = np.radians(180 - 62 * (v - 0.5))
        w = 0.085 * np.sin(np.pi * (0.12 + 0.76 * v)) ** 0.7
        rad = 0.352 - 0.012 * a * a
        return np.stack([a * w + 0.055, 0.36 + np.cos(s) * rad, np.sin(s) * rad], 1)

    def plug2(u, v):
        a = (u - 0.5) * 2
        s = np.radians(180 - 44 * (v - 0.5))
        w = 0.045 * (1 - v) ** 0.7 + 0.004
        rad = 0.354 - 0.010 * a * a
        return np.stack([a * w - 0.085, 0.36 + np.cos(s) * rad, np.sin(s) * rad], 1)
    parts.append(sheet(r, "plug", plug, 4, 7, "ball", scutes(7, 11), thick=0.012, inner=False, mesh="ShellBall", density=1.1, away=(0, 0.36, 0)))
    parts.append(sheet(r, "plug2", plug2, 3, 5, "ball", scutes(6, 8), thick=0.012, inner=False, mesh="ShellBall", density=1.1, away=(0, 0.36, 0)))
    return r, parts, b


FEET = {"wristL": (0.17, 0.085, 0.29), "wristR": (-0.17, 0.085, 0.29), "ankleL": (0.18, 0.06, -0.27), "ankleR": (-0.18, 0.06, -0.27)}


def stand(r, pose, lift=None, plant=True):
    """Feet stay on the ground wherever the body goes. lift: {bone: (dx, dy, dz)} moves a foot."""
    lift = lift or {}
    for s, x in (("L", 1), ("R", -1)):
        for up, low, tip, bend in (("shoulder", "elbow", "wrist", v3(0.5 * x, 0, -1)), ("thigh", "knee", "ankle", v3(0.6 * x, 0, 1))):
            goal = v3(*FEET[tip + s]) + v3(*lift.get(tip + s, (0, 0, 0)))
            r.reach(pose, up + s, low + s, tip + s, goal, bend)
            rot, _ = r.solve(pose) # the foot stays level
            i = r.names.index(tip + s)
            m = rot[i].T
            w = np.sqrt(max(1 + np.trace(m), 1e-9)) / 2
            q = np.array([(m[2, 1] - m[1, 2]), (m[0, 2] - m[2, 0]), (m[1, 0] - m[0, 1])]) / (4 * w)
            level = np.array([*q, w])
            tilt = lift.get("tilt" + tip + s)
            pose[tip + s] = level if tilt is None else qmul(level, quat((1, 0, 0), tilt))
    return pose


def clips(r):
    w = lambda f, n: np.sin(2 * np.pi * f / n)

    def curl(k, pose=None):
        """k from 0 to 1: drops, tucks its legs in and folds nose to tail."""
        pose = pose if pose is not None else {}
        pose["root"] = (euler(0), v3(0, -0.02 * k, 0))
        pose["hips"] = (euler(-52 * k), v3(0, 0.06 * k, 0.05 * k))
        pose["spine1"] = euler(28 * k)
        pose["spine2"] = euler(30 * k)
        pose["chest"] = euler(46 * k)
        pose["neck"] = euler(48 * k)
        pose["head"] = euler(40 * k)
        pose["tail1"] = euler(-60 * k)
        for s in "LR":
            pose["shoulder" + s] = euler(-60 * k)
            pose["elbow" + s] = euler(-70 * k)
            pose["wrist" + s] = euler(60 * k)
            pose["thigh" + s] = euler(-70 * k)
            pose["knee" + s] = euler(85 * k)
            pose["ankle" + s] = euler(-50 * k)
            pose["ear" + s] = euler(-70 * k)
        return pose

    def blend(k, a, b):
        out = {}
        for n in set(a) | set(b):
            qa, ta = a.get(n, euler()), 0
            qb, tb = b.get(n, euler()), 0
            if isinstance(qa, tuple):
                qa, ta = qa
            if isinstance(qb, tuple):
                qb, tb = qb
            if np.dot(qa, qb) < 0:
                qb = -qb
            q = qa * (1 - k) + qb * k
            out[n] = (q / np.linalg.norm(q), np.asarray(ta, float) * (1 - k) + np.asarray(tb, float) * k + np.zeros(3))
        return out

    def idle(f, n=90):
        breath = w(f, 45)
        sniff = w(f, 9) * (0.5 + 0.5 * w(f, 90))
        p = {"root": (euler(0), v3(0, 0.006 * breath, 0)), "chest": euler(0.8 * breath), "neck": euler(-6 + 5 * w(f, 90), 12 * w(f + 10, 90)),
             "head": euler(4 + 2.5 * sniff, 5 * w(f + 20, 90)), "tail1": euler(0, 5 * w(f, 45)),
             "earL": euler(4 * w(f, 30), 0, -6 * max(w(f, 45), 0)), "earR": euler(4 * w(f + 9, 30), 0, 6 * max(w(f + 20, 45), 0)),
             "jaw": euler(1.5 + 1.5 * sniff)}
        return stand(r, p)

    def swipe(f, n=48):
        back = keys(f, (0, 0), (14, 1), (22, 1), (27, 0), (48, 0))
        hit = keys(f, (18, 0), (25, 1), (30, 1), (44, 0))
        p = {"root": (euler(-20 * back + 6 * hit, 10 * back - 14 * hit), v3(0, 0.05 * back, -0.05 * back + 0.14 * hit)),
             "chest": euler(-8 * back + 6 * hit), "neck": euler(10 * back - 10 * hit), "jaw": euler(10 * hit),
             "tail1": euler(12 * back)}
        p = stand(r, p, {"wristL": (0, 0.10 * back, 0.05 * hit), "wristR": (0.10 * hit, 0.36 * back + 0.10 * hit, 0.10 * back + 0.28 * hit),
                         "tiltwristR": -50 * back + 40 * hit})
        return p

    def rear(f, n=60): # sits up on its haunches, forelegs held out
        k = keys(f, (0, 0), (18, 1), (42, 1), (58, 0))
        shake = w(f, 6) * keys(f, (20, 0), (26, 1), (38, 1), (42, 0))
        p = {"root": (euler(-48 * k, 0, 3 * shake), v3(0, 0.02 * k, 0.05 * k)), "neck": euler(20 * k, 4 * shake), "head": euler(14 * k), "jaw": euler(14 * k),
             "tail1": euler(30 * k)}
        p = stand(r, p, {"wristL": (0.02 * k, 0.42 * k, -0.08 * k), "wristR": (-0.02 * k, 0.42 * k, -0.08 * k), "tiltwristL": 40 * k, "tiltwristR": 40 * k})
        return p

    def flinch(f, n=24):
        k = keys(f, (0, 0), (4, 1), (9, 0.8), (22, 0))
        p = {"root": (euler(-8 * k, 0, 7 * k), v3(-0.02 * k, -0.05 * k, -0.10 * k)), "neck": euler(24 * k), "head": euler(10 * k, 10 * k), "jaw": euler(12 * k),
             "earL": euler(-50 * k), "earR": euler(-50 * k)}
        return stand(r, p)

    def collapse(f, n=60):
        a = keys(f, (0, 0), (10, 1), (18, 0.75), (60, 0.75))
        k = keys(f, (12, 0), (31, 1), (60, 1))
        bounce = keys(f, (30, 0), (34, 1), (40, 0))
        up = stand(r, {"root": (euler(-10 * a), v3(0, -0.04 * a, -0.03 * a)), "neck": euler(14 * a), "head": euler(8 * a)})
        down = {"root": (euler(0, 0, 97), v3(0.27, 0.29, 0)), "neck": euler(20, 14), "head": euler(8, 10), "jaw": euler(14), "tail1": euler(-15)}
        for s, x in (("L", 1), ("R", -1)):
            down.update({"shoulder" + s: euler(20 * x - 20), "elbow" + s: euler(-25), "wrist" + s: euler(35), "thigh" + s: euler(-10 * x), "knee" + s: euler(15), "ear" + s: euler(-40)})
        p = blend(k, up, down)
        q, t = p["root"]
        p["root"] = (q, t + v3(0, 0.03 * bounce, 0))
        return p

    def curl_up(f, n=60):
        k = keys(f, (0, 0), (14, 1), (60, 1))
        return blend(k, stand(r, {}), ball_pose(0, 0.012 * w(f, 40) if f > 20 else 0))

    def sleep(f, n=80): # in its ball, breathing (the last frame meets the first)
        return ball_pose(2.5 * w(f, 80), 0.02 + 0.02 * w(f, 40))

    def ball_pose(turn, bob=0, slide=0.0, hop=0.0):
        p = curl(1.0)
        p["ball"] = (quat((1, 0, 0), turn), v3(0, bob * 0.3 + hop, slide))
        return p

    def roll(f, n=70): # curls (0-9), rolls on the spot, strikes at 40, opens again
        if f < 9:
            return blend(smooth(0, 9, f), stand(r, {}), ball_pose(0))
        if f >= 58:
            return blend(1 - smooth(58, 69, f), stand(r, {}), ball_pose(0))
        turn = keys(f, (9, 0), (20, 300), (30, 1200), (40, 2160), (50, 2880), (58, 3240))
        turn = np.interp(f, [9, 16, 24, 32, 40, 48, 54, 58], [0, 170, 640, 1400, 2160, 2780, 3140, 3240])
        slide = keys(f, (9, 0), (24, -0.35), (32, -0.30), (40, 0.55), (47, 0.35), (58, 0))
        hop = abs(np.sin(np.pi * np.clip((f - 40) / 9, 0, 1))) * 0.18
        return ball_pose(turn, 0, slide, hop)

    def stomp(f, n=56):
        k = keys(f, (0, 0), (20, 1), (30, 1), (36, 0), (56, 0))
        hit = keys(f, (34, 0), (37, 1), (48, 0))
        p = {"root": (euler(-30 * k + 5 * hit), v3(0, 0.06 * k - 0.04 * hit, 0.02 * k)), "neck": euler(12 * k + 12 * hit), "tail1": euler(16 * k)}
        return stand(r, p, {"wristL": (0, 0.30 * k, 0.02 * k), "wristR": (0, 0.30 * k, 0.02 * k), "tiltwristL": -25 * k, "tiltwristR": -25 * k})

    def bite(f, n=52):
        back = keys(f, (0, 0), (18, 1), (28, 1), (34, 0))
        hit = keys(f, (28, 0), (35, 1), (39, 1), (50, 0))
        open_ = keys(f, (14, 0), (28, 1), (33, 1), (36, 0))
        p = {"root": (euler(6 * hit), v3(0, -0.03 * back, -0.08 * back + 0.14 * hit)), "chest": euler(-4 * back), "neck": euler(-16 * back + 10 * hit),
             "head": euler(-14 * open_), "jaw": euler(38 * open_)}
        return stand(r, p)

    def emerge(f, n=44):
        if f < 14:
            return ball_pose(-14 * (14 - f), 0.0, 0, 0.0)
        return blend(1 - smooth(14, 32, f), stand(r, {"neck": euler(-10 * keys(f, (24, 0), (34, 1), (43, 0)))}), ball_pose(0))
    return {"Idle": (90, idle), "ClawSwipe": (48, swipe), "RearUp": (60, rear), "CurlUp": (60, curl_up), "Sleep": (80, sleep), "Flinch": (24, flinch), "Collapse": (60, collapse),
            "Roll": (70, roll), "Stomp": (56, stomp), "Bite": (52, bite), "Emerge": (44, emerge)}


if __name__ == "__main__":
    r, parts, soft = make()
    build(sys.argv[1], r, parts, clips(r), occluders=soft.distance).save("/tmp/armadillo_texture.png")
