"""Common octopus (Octopus vulgaris): eight arms of eight joints each; sits on the ground or floats in the air."""
import sys

from kit import *

ARM, HEAD, SIPHON = 1, 2, 3
SEGMENTS = [0.100, 0.100, 0.092, 0.086, 0.080, 0.072, 0.060, 0.050]
BASE = 0.082 # from the middle to where an arm begins
HIGH = 0.125
ALONG = np.concatenate([[0], np.cumsum(SEGMENTS)])
RADII = np.interp(ALONG / ALONG[-1], [0, 0.15, 0.5, 0.85, 1], [0.050, 0.043, 0.027, 0.012, 0.005])


def angle(i): # arm 0 is the front left one, then round by the left side to the back; 4 to 7 the same on the right
    return (22.5 + 45 * i) if i < 4 else -(22.5 + 45 * (i - 4))


def outward(i):
    a = np.radians(angle(i))
    return v3(np.sin(a), 0, np.cos(a))


def rig_():
    r = Rig()
    r.add("root", None, (0, 0, 0))
    r.add("body", "root", (0, HIGH, 0))
    r.add("head", "body", (0, 0.185, -0.005))
    r.add("mantle1", "head", (0, 0.285, -0.050))
    r.add("mantle2", "mantle1", (0, 0.405, -0.140))
    for s, x in (("L", 1), ("R", -1)):
        r.add("side" + s, "mantle1", (0.075 * x, 0.370, -0.110))
    r.add("siphon", "head", (0.055, 0.215, 0.050))
    for i in range(8):
        d = outward(i)
        parent = "body"
        for j in range(8):
            parent = r.add(f"arm{i}_{j}", parent, v3(0, HIGH - 0.01, 0) + d * (BASE + ALONG[j]))
    return r


def skin(c):
    """Rusty brown with a net of dark lines, pale flecks and small warts; cream below."""
    d1, d2 = cells(c.p + 0.010 * fbm(c.p, 30, 3, 5)[:, None], 46, 2)[:2]
    net = smooth(0.0, 0.16, d2 - d1)
    cloud = fbm(c.p, 11, 5, 3)
    fine = fbm(c.p, 85, 3, 9)
    base = mix(v3(0.300, 0.105, 0.055), v3(0.600, 0.285, 0.150), smooth(0.30, 0.70, cloud))
    base = base * (0.72 + 0.28 * net + 0.35 * (fine - 0.5))[:, None]
    warts = smooth(0.30, 0.12, cells(c.p, 62, 6)[0]) * smooth(0.45, 0.62, fbm(c.p, 20, 2, 4))
    base = mix(base, v3(0.80, 0.62, 0.46), warts * 0.55)
    dark = smooth(0.60, 0.72, fbm(c.p, 17, 4, 21))
    base = mix(base, v3(0.150, 0.050, 0.035), dark * 0.6)
    below = smooth(-0.05, -0.55, c.n[:, 1]) * (c.p[:, 1] < HIGH + 0.03)
    pale = mix(v3(0.74, 0.56, 0.46), v3(0.88, 0.75, 0.65), fine)
    out = mix(base, pale, below * 0.92)
    # bars across the arms
    far = np.hypot(c.p[:, 0], c.p[:, 2])
    bars = smooth(0.35, 0.85, np.sin(far * 62 + 3 * cloud)) * smooth(0.18, 0.30, far) * (1 - below)
    out = mix(out, v3(0.72, 0.46, 0.30), bars * 0.35)
    mouth = smooth(0.030, 0.012, far) * (c.p[:, 1] < HIGH)
    out = mix(out, v3(0.06, 0.03, 0.03), mouth)
    ring = smooth(0.026, 0.017, np.linalg.norm(np.abs(c.p) * v3(1, 1, 1) - v3(0.080, 0.262, 0.040), axis=1))
    out = mix(out, v3(0.200, 0.075, 0.045), ring * 0.7)
    return out, 0.0035 * warts + 0.0022 * net + 0.002 * fine


def eye_paint(c):
    x = np.sign(c.p[:, 0].mean())
    out = unit(v3(1.0 * x, 0.18, 0.62))
    side = unit(np.cross(UP, out))
    h, v = c.n @ side, c.n @ np.cross(out, side)
    front = c.n @ out
    grain = noise(c.p, 420, 3)
    iris = mix(v3(0.78, 0.56, 0.20), v3(0.98, 0.86, 0.52), grain)
    lid = smooth(0.62, 0.48, front)
    pupil = smooth(0.05, -0.05, np.maximum(np.abs(v) - 0.17 - 0.05 * h * h, np.abs(h) - 0.56)) * (front > 0)
    col = mix(iris, v3(0.32, 0.13, 0.075), lid)
    col = mix(col, v3(0.010, 0.008, 0.010), pupil)
    shine = smooth(0.16, 0.08, np.hypot(h - 0.22, v - 0.32)) * (front > 0)
    return mix(col, v3(1, 1, 1), shine), None


def make():
    r = rig_()
    b = Soft(r)
    b.ball((0, HIGH + 0.012, 0), (0.102, 0.052, 0.102), "body", 0.04)
    b.ball((0, 0.225, -0.005), (0.074, 0.075, 0.074), "head", 0.05, HEAD)
    for s, x in (("L", 1), ("R", -1)):
        b.ball((0.055 * x, 0.258, 0.026), (0.034, 0.035, 0.036), "head", 0.025, HEAD)
        b.cone((0.056 * x, 0.292, 0.012), (0.062 * x, 0.315, 0.004), 0.010, 0.004, "head", 0.014, HEAD)
        b.ball((0.058 * x, 0.370, -0.112), (0.060, 0.082, 0.078), "side" + s, 0.05)
    b.ball((0, 0.330, -0.082), (0.092, 0.080, 0.088), "mantle1", 0.05)
    b.ball((0, 0.415, -0.148), (0.098, 0.102, 0.098), "mantle2", 0.06)
    b.ball((0, 0.480, -0.198), (0.056, 0.062, 0.056), "mantle2", 0.06)
    b.cone((0.050, 0.225, 0.040), (0.070, 0.205, 0.100), 0.024, 0.016, "siphon", 0.018, SIPHON)
    for i in range(8):
        d = outward(i)
        at = lambda s: v3(0, HIGH - 0.01, 0) + d * (BASE + s)
        for j in range(8):
            b.cone(at(ALONG[j]), at(ALONG[j + 1]), RADII[j], RADII[j + 1], f"arm{i}_{j}", 0.035 if j < 1 else 0.004, ARM)
        # the web between this arm and the next
        a = np.radians((angle(i) + (angle(i + 1) if i not in (3, 7) else 180 if i == 3 else -180)) / 2) if i not in (3, 7) else (np.pi if i == 3 else 0)
        m = v3(np.sin(a), 0, np.cos(a))
        b.ball(v3(0, HIGH, 0) + m * 0.115, (0.058, 0.026, 0.058), "body", 0.045)
    warty = lambda p: 0.004 * (fbm(p, 45, 2, 6) - 0.5) * smooth(0.14, 0.22, p[:, 1])
    parts = [b.part("body", skin, 4500, cell=0.0065, softness=0.020, displace=warty)]
    for s, x in (("L", 1), ("R", -1)):
        parts.append(sphere(r, "eye" + s, (0.0640 * x, 0.2625, 0.0370), 0.0280, "head", eye_paint, 6, density=2.6))

    def cup_paint(c):
        inner = smooth(0.62, 0.40, c.u)
        return mix(v3(0.93, 0.80, 0.70), v3(0.48, 0.24, 0.20), inner), None

    def cup(name, c, out, size, bones):
        """A sucker: five triangles, the hole painted on."""
        side = unit(np.cross(out, v3(0.3, 0.1, 0.9)))
        up = np.cross(out, side)
        turn = np.arange(5) * 2 * np.pi / 5
        rim = c + (np.outer(np.cos(turn), side) + np.outer(np.sin(turn), up)) * size
        verts = np.concatenate([[c + out * size * 0.55], rim])
        faces = [(0, 1 + j, 1 + (j + 1) % 5) for j in range(5)]
        w = np.zeros((6, len(r.names)))
        for bone, value in bones.items():
            w[:, r.names.index(bone)] = value
        normals = np.concatenate([[out], unit(rim - c + out * size * 0.6)])
        uv = np.stack([[0, 1, 1, 1, 1, 1], np.arange(6) / 5, np.zeros(6)], 1)
        parts.append(Part(name, verts, faces, w, cup_paint, normals, uv, density=0.6))
    # two rows of suckers under each arm
    for i in range(8):
        d = outward(i)
        side = np.cross(UP, d)
        s_, n = 0.05, 0
        while s_ < ALONG[-1] * 0.86:
            rad = np.interp(s_, ALONG, RADII)
            size = rad * 0.40
            j = int(np.searchsorted(ALONG, s_) - 1)
            t = (s_ - ALONG[j]) / SEGMENTS[j]
            k = {f"arm{i}_{j}": 1.0}
            if t > 0.7 and j < 7:
                k = {f"arm{i}_{j}": 1 - (t - 0.7) / 0.6, f"arm{i}_{j + 1}": (t - 0.7) / 0.6}
            elif t < 0.3 and j > 0:
                k = {f"arm{i}_{j}": 0.5 + t / 0.6, f"arm{i}_{j - 1}": 0.5 - t / 0.6}
            lean = unit(-UP + side * 0.45 * (1 if n % 2 else -1))
            c = v3(0, HIGH - 0.01, 0) + d * (BASE + s_) + lean * rad * 0.93
            cup(f"cup{i}_{n}", c, lean, size, k)
            s_ += size * 1.55 + 0.004
            n += 1
    return r, parts, b


def clips(r):
    names = [[f"arm{i}_{j}" for j in range(8)] for i in range(8)]
    left = lambda i: 1 if i < 4 else -1
    order = [0, 1, 2, 3, 0, 1, 2, 3] # 0: a front arm, 3: a back arm

    def ground(i, j, f, n, calm=1.0):
        """An arm resting on the ground, its end curled and slowly winding."""
        t = j / 7
        w = wave(f, n, i * 0.29 - t * 0.55)
        side = left(i) * (1 if (i % 2) else -1)
        pitch = np.interp(j, [0, 1, 2, 3, 4, 5, 6, 7], [-22, -34, -14, 0, 3, 10, 24, 34]) + calm * w * (2 + 10 * t * t)
        yaw = side * (np.interp(j, [0, 2, 4, 7], [0, 8, 30, 112])) + calm * 16 * w * t
        return pitch, yaw

    def hang(i, j, f, n, open_=1.0):
        """An arm in the air: out from the body, down, and the tip curling out again."""
        t = j / 7
        w = wave(f, n, i * 0.125 - t * 0.6)
        pitch = np.interp(j, [0, 1, 2, 4, 6, 7], [-16, -36, -54, -62, -38, -12]) * (1.15 - 0.15 * open_) + (6 + 13 * t) * w + 14 * (open_ - 1)
        yaw = left(i) * (6 + 26 * t) * (1 if i % 2 else -0.6) + 9 * t * wave(f, n, i * 0.31)
        return pitch, yaw

    def make_pose(f, air, n=60, height=None, body=(0, 0, 0), shift=(0, 0, 0), mantle=(0, 0), breath=None, arms=None, inside=False, spin=0.0, floor=True):
        """air: floats. arms: (i, j, resting pitch, resting yaw) -> pitch, yaw."""
        bob = 0.022 * wave(f, n)
        y = (0.44 + bob if height is None else height) if air else (0.0 if height is None else height)
        p = {"root": (euler(), v3(0, 0, 0)), "body": (euler(*body), v3(0, y, 0) + v3(*shift))}
        br = wave(f, 30) if breath is None else breath
        p["mantle1"] = euler(mantle[0] + 1.5 * br, 0, mantle[1])
        p["mantle2"] = euler(mantle[0] * 1.3 + 2 * br, 0, mantle[1] * 1.3)
        for s, x in (("L", 1), ("R", -1)):
            p["side" + s] = (euler(), v3(0.013 * br * x, 0, 0))
        p["siphon"] = euler(5 * br, 4 * br)
        for i in range(8):
            def shape(j, i=i):
                a = hang(i, j, f, n) if air else ground(i, j, f, n)
                return a if arms is None else arms(i, j, *a)
            lie = (lambda j, i=i: RADII[j + 1] * 1.25 + 0.002) if floor else None
            r.trail(p, names[i], shape, lie, inside)
        return p

    def both(name, frames, fn, out):
        out[name] = (frames, lambda f, n=None: fn(f, False))
        out["Float" + name] = (frames, lambda f, n=None: fn(f, True))

    def idle(f, air):
        return make_pose(f, air, 120 if not air else 60, body=(2 * wave(f, 120), 3 * wave(f, 120, 0.25), 0), mantle=(3 * wave(f, 60, 0.2), 3 * wave(f, 120)))

    def lash(f, air, n=52): # the two front arms go up and whip down on the target
        up, hit = keys(f, (0, 0), (16, 1), (21, 1), (27, 0)), keys(f, (21, 0), (27, 1), (32, 1), (50, 0))

        def arms(i, j, pitch, yaw):
            if order[i] == 0:
                late = 6 * j / 7 * np.sin(np.pi * np.clip((f - 20) / 12, 0, 1))
                a = 62 + 9 * j
                b = 14 - 5 * j - late * 4
                yaw2 = -left(i) * 16
                return pitch * (1 - up) * (1 - hit) + a * up + b * hit, yaw * (1 - up) * (1 - hit) + yaw2 * hit
            return pitch, yaw
        return make_pose(f, air, 52, body=(-14 * up + 16 * hit, 0, 0), shift=(0, 0.05 * up, -0.05 * up + 0.16 * hit), mantle=(8 * up - 12 * hit, 0), arms=arms)

    def grab(f, air, n=62): # leaps on the target with all arms open, closes them and hops back
        go, open_ = keys(f, (6, 0), (12, -0.12), (26, 1), (40, 1), (60, 0)), keys(f, (4, 0), (20, 1), (26, 1), (31, 0))
        shut = keys(f, (25, 0), (32, 1), (40, 1), (54, 0))
        hop = keys(f, (8, 0), (18, 1), (27, 0.75), (40, 0.7), (50, 0.5), (60, 0))

        def arms(i, j, pitch, yaw):
            k = max(open_, shut)
            if order[i] < 3:
                spread = 24 + 4 * j + (order[i] == 1) * 12
                close = 26 - 17 * j
                turn = -left(i) * [8, 38, 66][order[i]]
                return pitch * (1 - k) + spread * open_ * (1 - shut) + close * shut, yaw * (1 - k) + turn * k
            return pitch * (1 - hop * 0.6) - 30 * hop, yaw
        return make_pose(f, air, 62, body=(-26 * open_ + 10 * shut, 0, 0), shift=(0, (0.10 if air else 0.30) * hop, 0.60 * go), mantle=(-8 * open_ + 10 * shut, 0), arms=arms)

    def jet(f, air, n=66): # turns its mantle to the target and shoots at it, the arms trailing behind
        turn = keys(f, (2, 0), (16, 1), (42, 1), (64, 0))
        go = keys(f, (15, 0), (22, -0.12), (33, 1), (37, 1), (60, 0))
        rise = keys(f, (2, 0), (16, 1), (44, 1), (64, 0))
        squeeze = wave(f, 11) * turn

        def arms(i, j, pitch, yaw): # seen from the body: a tight bundle under it
            w = wave(f, 11, -j * 0.09)
            return pitch * (1 - turn) + turn * (-83 + 5 * w + (16 * keys(f, (12, 0), (17, 1), (22, 0)))), yaw * (1 - turn)
        # the mantle leans back at rest: +46 more lays it level, after the turn toward the target
        q = qmul(quat((1, 0, 0), 46 * turn + 6 * squeeze), quat((0, 1, 0), 180 * smooth(0, 1, turn)))
        p = make_pose(f, air, 66, height=(0.44 if air else 0) + (0.05 if air else 0.42) * rise, breath=squeeze, mantle=(-24 * turn, 0))
        place = p["body"][1] + v3(0, 0, 0.72 * go)
        p["body"] = (q, place)
        near = turn
        for i in range(8):
            free = dict(p)
            r.trail(free, names[i], lambda j, i=i: arms(i, j, *(hang(i, j, f, 66) if air else ground(i, j, f, 66))), None, True)
            if near >= 1:
                p.update({n_: free[n_] for n_ in names[i]})
            else:
                r.trail(p, names[i], lambda j, i=i: hang(i, j, f, 66) if air else ground(i, j, f, 66), lambda j: RADII[j + 1] * 1.25 + 0.002)
                p.update(blend(near, {n_: p[n_] for n_ in names[i]}, {n_: free[n_] for n_ in names[i]}))
        return p

    def ink(f, air, n=58): # swells, bends forward and blows through the siphon
        fill, blow = keys(f, (0, 0), (20, 1), (25, 1), (30, 0)), keys(f, (25, 0), (30, 1), (40, 1), (56, 0))

        def arms(i, j, pitch, yaw):
            lift = (34 + 5 * j) * (1 - 0.25 * order[i])
            return pitch * (1 - 0.7 * blow) + 0.7 * blow * lift, yaw * (1 - 0.6 * blow)
        shake = 1.5 * wave(f, 4) * blow
        p = make_pose(f, air, 58, body=(-10 * fill + 13 * blow + shake, 0, 0), shift=(0, 0.06 * fill + 0.03 * blow, -0.06 * fill + 0.03 * blow), breath=2.2 * fill - 1.8 * blow, mantle=(-10 * fill + 16 * blow, 0), arms=arms)
        p["siphon"] = euler(-24 * blow, -24 * blow)
        return p

    def display(f, air, n=70): # lifts all arms like an umbrella and turns once round
        up = keys(f, (0, 0), (18, 1), (50, 1), (68, 0))

        def arms(i, j, pitch, yaw):
            w = wave(f, 24, i * 0.125 - j * 0.07)
            return pitch * (1 - up) + up * ((12 + 6.5 * j) + 9 * w), yaw * (1 - up) + up * 20 * j / 7 * left(i)
        return make_pose(f, air, 70, body=(0, 360 * smooth(12, 58, f), 0), shift=(0, (0.10 if not air else 0.03) * up, 0), breath=1.2 * wave(f, 14) * up, arms=arms)

    def flinch(f, air, n=26):
        k = keys(f, (0, 0), (4, 1), (9, 0.8), (25, 0))

        def arms(i, j, pitch, yaw):
            fwd = 34 if order[i] < 2 else -6
            return pitch + k * (fwd + 3 * j), yaw * (1 - 0.4 * k)
        return make_pose(f, air, 26, body=(-20 * k, 8 * k, 6 * k), shift=(0, 0.03 * k, -0.11 * k), breath=-1.8 * k, mantle=(-20 * k, 8 * k), arms=arms)

    def collapse(f, air, n=72): # goes limp; from the air it first sinks to the ground
        down = smooth(2, 30, f) ** 1.5
        limp = keys(f, (6, 0), (34, 1), (72, 1))
        thud = keys(f, (29, 0), (33, 1), (40, 0))
        high = (0.44 * (1 - down)) if air else 0.03 * keys(f, (0, 0), (8, 1), (18, 0))

        def arms(i, j, pitch, yaw):
            flat = np.interp(j, [0, 1, 2, 7], [-12, -20, -8, 0])
            return pitch * (1 - limp) + flat * limp, yaw * (1 - limp) + limp * left(i) * (1 if i % 2 else -1) * 7 * j * (0.6 + 0.2 * order[i])
        return make_pose(f, air, 72, height=high - 0.062 * limp - 0.008 * thud, body=(8 * limp, 0, 14 * limp), breath=-1.6 * limp + thud, mantle=(-24 * limp - 6 * thud, 40 * limp), arms=arms)

    def sleep(f, air, n=90):
        b = wave(f, 90)

        def arms(i, j, pitch, yaw):
            side = left(i) * (1 if i % 2 else -1)
            if air: # rolled up under it
                return -34 - 15 * j + 2 * b, side * 5 * j
            return np.interp(j, [0, 1, 2, 7], [-25, -30, 0, 0]), side * (26 * j) * 0.95
        return make_pose(f, air, 90, height=(0.43 + 0.018 * b) if air else -0.034, body=(4, 0, 0), breath=1.2 * b, mantle=(9 + b, 4), arms=arms)

    def arrive(f, air, n=58): # drifts down with its arms open
        up = keys(f, (0, 1), (34, 0.02), (40, 0))
        open_ = keys(f, (0, 1), (24, 1), (42, 0))

        def arms(i, j, pitch, yaw):
            return pitch * (1 - open_) + open_ * (18 + 5 * j + 6 * wave(f, 20, -0.1 * j)), yaw * (1 - open_)
        return make_pose(f, air, 58, height=(0.44 if air else 0) + 0.75 * up - 0.03 * keys(f, (34, 0), (41, 1), (52, 0)), breath=wave(f, 20), arms=arms)
    out = {}
    for name, frames, fn in (("Idle", 120, idle), ("Lash", 52, lash), ("Grab", 62, grab), ("Jet", 66, jet), ("Ink", 58, ink), ("Display", 70, display), ("Flinch", 26, flinch),
                             ("Collapse", 72, collapse), ("Sleep", 90, sleep), ("Arrive", 58, arrive)):
        both(name, frames, fn, out)
    return out


if __name__ == "__main__":
    r, parts, soft = make()
    build(sys.argv[1], r, parts, clips(r), occluders=soft.distance)
