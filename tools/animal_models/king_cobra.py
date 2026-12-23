"""King cobra (Ophiophagus hannah): one long spine that winds over the ground with a raised, hooded front; or floats."""
import sys

from kit import *

NB, NF = 24, 10          # joints of the back part (toward the tail) and of the front part (toward the head)
LB, LF = 0.074, 0.070    # their lengths
Y = 0.052                # the spine's height when it lies on the ground
BACK = NB * LB
FRONT = NF * LF
HOOD, HEADTAG, JAW = 1, 2, 3


def radius(z):
    """The body's radius at rest, by the place along it."""
    return np.interp(z, [-BACK, -BACK * 0.93, -BACK * 0.7, -BACK * 0.35, 0, FRONT * 0.45, FRONT * 0.85, FRONT],
                     [0.004, 0.012, 0.030, 0.047, 0.051, 0.044, 0.036, 0.033])


def rig_():
    r = Rig()
    r.add("root", None, (0, 0, 0))
    r.add("mid", "root", (0, Y, 0))
    parent = "mid"
    for j in range(NB):
        parent = r.add(f"back{j}", parent, (0, Y, -LB * j))
    parent = "mid"
    for j in range(NF):
        parent = r.add(f"front{j}", parent, (0, Y, LF * j))
    r.add("head", parent, (0, Y, FRONT))
    r.add("jaw", "head", (0, Y - 0.008, FRONT + 0.012))
    r.add("tongue", "head", (0, Y - 0.010, FRONT + 0.060))
    r.add("fork", "tongue", (0, Y - 0.010, FRONT + 0.115))
    for j in (6, 7, 8):
        for s, x in (("L", 1), ("R", -1)):
            r.add(f"rib{j}{s}", f"front{j}", (0.030 * x, Y, LF * (j + 0.5)))
    return r


def scales(c, p, z):
    """Rows of scales that point to the tail: edge (0 at a scale's rim), and a number for each scale."""
    around = np.arctan2(p[:, 0], p[:, 1] - Y) # 0 on the back
    rows = 9
    size = 0.0145
    a = around / (2 * np.pi) * rows * 2
    b = z / size
    row = np.floor(b)
    best, who = np.full(len(z), 9.0), np.zeros(len(z))
    for k in (0, 1):
        rr = row + k
        off = (rr % 2) * 0.5
        col = np.floor(a - off + 0.5)
        dx, dy = a - off - col, b - rr
        d = np.hypot(dx * 1.05, np.where(dy > 0, dy * 0.95, dy * 0.72))
        near = d < best
        best, who = np.where(near, d, best), np.where(near, rr * 53.7 + col * 17.3, who)
    return np.clip(0.62 - best, 0, 1), np.modf(np.abs(np.sin(who) * 4375.5))[0]


def skin(c):
    """Olive brown with pale bands that point to the head; a cream throat and belly with broad plates."""
    p, z = c.p, c.p[:, 2]
    rim, number = scales(c, p, z)
    cloud = fbm(p, 16, 4, 5)
    olive = mix(v3(0.250, 0.215, 0.105), v3(0.440, 0.380, 0.190), cloud)
    olive = mix(olive, v3(0.110, 0.092, 0.050), smooth(-0.35 * BACK, -0.95 * BACK, z) * 0.75)
    olive = olive * (0.72 + 0.35 * number)[:, None]
    # bands: chevrons with a dark rim, narrower toward the tail
    side = np.abs(p[:, 0]) / np.maximum(radius(z), 0.01)
    at = (z - 0.030 * np.minimum(side, 1.6) + 0.006 * (cloud - 0.5)) / 0.128
    d = np.abs(at - np.round(at))
    pale = smooth(0.150, 0.105, d)
    dark = smooth(0.300, 0.200, d) * (1 - pale)
    olive = mix(olive, olive * 0.45, dark * 0.8)
    olive = mix(olive, v3(0.830, 0.740, 0.460) * (0.82 + 0.2 * number)[:, None], pale * 0.88)
    gap = smooth(0.10, 0.0, rim)
    olive = mix(olive, v3(0.045, 0.036, 0.022), gap * 0.75)
    h = 0.0040 * np.sqrt(rim)
    # the belly
    front = smooth(0.10 * FRONT, 0.75 * FRONT, z)
    plate = np.modf(np.abs(z) / 0.0205)[0]
    line = smooth(0.13, 0.03, np.minimum(plate, 1 - plate))
    cream = mix(v3(0.640, 0.560, 0.370), v3(0.900, 0.790, 0.480), front)
    cream = mix(cream, v3(0.930, 0.700, 0.290), smooth(0.80 * FRONT, FRONT, z) * 0.55)
    cream = cream * (0.88 + 0.2 * fbm(p, 60, 3, 2))[:, None]
    bars = smooth(0.60, 0.80, np.sin(z / 0.118 * 2 * np.pi)) * smooth(0.2 * FRONT, 0.45 * FRONT, z) * smooth(0.97 * FRONT, 0.90 * FRONT, z)
    cream = mix(cream, v3(0.130, 0.095, 0.060), bars * 0.75)
    cream = mix(cream, cream * 0.42, line)
    below = smooth(-0.30, -0.52, c.n[:, 1])
    out = mix(olive, cream, below)
    h = h * (1 - below) - 0.0022 * line * below
    # the head: broad smooth shields, dark seams between them
    head = smooth(FRONT - 0.004, FRONT + 0.012, z)
    e1, e2, idn = cells(np.stack([np.abs(p[:, 0]), p[:, 1] * 0.6, z], 1), 46, 11)[:3]
    seam = smooth(0.09, 0.02, e2 - e1)
    top = mix(v3(0.320, 0.270, 0.130), v3(0.500, 0.420, 0.215), fbm(p, 40, 3, 8))
    top = mix(top, v3(0.060, 0.048, 0.030), seam * 0.85)
    lips = smooth(Y + 0.010, Y + 0.002, p[:, 1])
    top = mix(top, v3(0.850, 0.730, 0.430), lips * 0.85)
    for zz in np.arange(FRONT + 0.028, FRONT + 0.115, 0.0165): # seams between the lip shields
        top = mix(top, v3(0.10, 0.075, 0.045), smooth(0.0022, 0.0010, np.abs(z - zz)) * smooth(Y + 0.016, Y + 0.010, p[:, 1]) * smooth(Y - 0.024, Y - 0.018, p[:, 1]) * 0.8)
    slit = smooth(0.0030, 0.0012, np.abs(p[:, 1] - (Y - 0.0065 - 0.05 * (z - FRONT - 0.05) * (z < FRONT + 0.05)))) * (z > FRONT + 0.022)
    top = mix(top, v3(0.05, 0.025, 0.02), slit)
    nose = smooth(0.0050, 0.0028, np.linalg.norm(np.abs(p) - v3(0.0165, Y + 0.0085, FRONT + 0.105), axis=1))
    top = mix(top, v3(0.03, 0.02, 0.02), nose)
    out = mix(out, top, head)
    h = h * (1 - head) - 0.0016 * seam * head
    # inside the mouth
    return out, h


def make():
    r = rig_()
    b = Soft(r)
    for j in range(NB):
        z = -LB * j
        b.cone((0, Y, z), (0, Y, z - LB), radius(z), radius(z - LB), f"back{j}", 0.004)
    for j in range(NF):
        z = LF * j
        b.cone((0, Y, z), (0, Y, z + LF), radius(z), radius(z + LF), f"front{j}", 0.004)
    # the hood, open at rest; the ribs draw it in
    for j, w in ((6, 0.036), (7, 0.052), (8, 0.044)):
        for s, x in (("L", 1), ("R", -1)):
            z = LF * (j + 0.5)
            b.ball((x * (0.026 + w * 0.55), Y - 0.004, z), (w, 0.019, 0.066), f"rib{j}{s}", 0.022, HOOD)
    H = v3(0, Y, FRONT)
    b.ball(H + v3(0, 0.008, 0.032), (0.0400, 0.0290, 0.052), "head", 0.018, HEADTAG)
    b.ball(H + v3(0, 0.008, 0.082), (0.0305, 0.0225, 0.040), "head", 0.020, HEADTAG)
    for x in (1, -1):
        b.cone(H + v3(0.021 * x, 0.020, 0.040), H + v3(0.018 * x, 0.017, 0.085), 0.012, 0.009, "head", 0.012, HEADTAG)
    parts = [b.part("body", skin, 11500, cell=0.0064, softness=0.012)]
    # the lower jaw is a part of its own, so that the mouth opens cleanly
    j = Soft(r)
    j.ball(H + v3(0, -0.0145, 0.036), (0.0335, 0.0125, 0.045), "jaw", 0.01, JAW)
    j.ball(H + v3(0, -0.0135, 0.080), (0.0255, 0.0100, 0.036), "jaw", 0.012, JAW)

    def jaw_paint(c):
        inside = smooth(Y - 0.0085, Y - 0.0055, c.p[:, 1]) * smooth(0.3, 0.7, c.n[:, 1])
        cream = mix(v3(0.85, 0.70, 0.38), v3(0.95, 0.83, 0.55), fbm(c.p, 50, 3))
        seams = smooth(0.09, 0.02, cells(c.p, 60, 4)[1] - cells(c.p, 60, 4)[0])
        cream = mix(cream, cream * 0.55, seams)
        return mix(cream, v3(0.72, 0.34, 0.32), inside), None
    parts.append(j.part("jaw", jaw_paint, 420, cell=0.0045, softness=0.001))
    parts.append(sphere(r, "palate", H + v3(0, -0.0085, 0.066), (0.026, 0.0065, 0.046), "head", lambda c: (mix(v3(0.55, 0.20, 0.20), v3(0.85, 0.50, 0.47), fbm(c.p, 60, 3)), None), 6, density=0.8))
    for x in (1, -1):
        def eye(c, x=x):
            out = unit(v3(x, 0.15, 0.35))
            d = np.linalg.norm(c.n - out, axis=1)
            iris = mix(v3(0.72, 0.42, 0.10), v3(0.34, 0.16, 0.04), smooth(0.45, 0.8, d))
            col = mix(v3(0.01, 0.01, 0.01), iris, smooth(0.36, 0.44, d))
            glint = smooth(0.22, 0.10, np.linalg.norm(c.n - unit(v3(x, 0.55, 0.5)), axis=1))
            return mix(col, v3(1, 1, 1), glint), None
        parts.append(sphere(r, f"eye{x}", H + v3(0.0268 * x, 0.0145, 0.070), 0.0088, "head", eye, 7, density=2.5))
        fang = [H + v3(0.0125 * x, -0.006, 0.098), H + v3(0.0128 * x, -0.018, 0.100), H + v3(0.0126 * x, -0.029, 0.095)]
        parts.append(tube(r, f"fang{x}", fang, [0.0036, 0.0025, 0.0004], "head", lambda c: (mix(v3(0.95, 0.90, 0.78), v3(0.99, 0.98, 0.94), c.u), None), 5, density=0.7))
        parts.append(tube(r, f"fork{x}", [H + v3(0.0008 * x, -0.0095, 0.110), H + v3(0.004 * x, -0.0095, 0.130), H + v3(0.011 * x, -0.0085, 0.150)], [0.0022, 0.0018, 0.0005],
                          "fork", lambda c: (np.tile(v3(0.12, 0.03, 0.04), (len(c.p), 1)), None), 4, density=0.4))
    parts.append(tube(r, "tongue", [H + v3(0, -0.0095, z) for z in (0.045, 0.080, 0.112)], [0.0032, 0.0030, 0.0024], "tongue",
                      lambda c: (mix(v3(0.55, 0.14, 0.16), v3(0.12, 0.03, 0.04), c.u), None), 5, density=0.4))
    return r, parts, b


def clips(r):
    back, front = [f"back{j}" for j in range(NB)], [f"front{j}" for j in range(NF)]
    low = lambda j: radius(-LB * (j + 1)) + 0.002

    def pose(f, air=False, at=(0, 0, 0), wind=None, rise=None, hood=1.0, mouth=0.0, tongue=0.0, head=(0, 0, 0), floor=True, tilt=None):
        """wind(j): (pitch, yaw) of the back part, yaw 0 is straight back. rise(j): the same of the front part."""
        p = {"root": (euler(), v3(0, 0, 0)), "mid": (euler(), v3(*at))}
        r.trail(p, back, wind, low if floor else None)
        r.trail(p, front, rise, (lambda j: radius(LF * (j + 1)) + 0.002) if floor else None)
        for j in (6, 7, 8):
            for s, x in (("L", 1), ("R", -1)):
                k = 1 - hood
                p[f"rib{j}{s}"] = (euler(), v3(-x * k * {6: 0.036, 7: 0.052, 8: 0.044}[j], 0, 0))
        turned(r, p, "head", euler(*head))
        p["jaw"] = euler(mouth * 48)
        p["tongue"] = (euler(-6 * tongue), v3(0, 0, -0.045 + 0.062 * tongue))
        p["fork"] = euler(-14 * tongue * wave(f, 5))
        return p

    def flick(f, *starts):
        return max([0.0] + [np.sin(np.pi * np.clip((f - s) / 16, 0, 1)) ** 0.6 for s in starts])

    def coil(f=0.0, slide=0.0, size=1.0): # a winding line: its heading swings to and fro along the body
        def shape(j):
            t = (j + 0.5) / NB
            return 0, size * (102 - 26 * t) * np.sin(2 * np.pi * (2.05 * t + 0.02 + slide)) + 0
        return shape

    def stand(lean=0.0, sway=0.0, height=1.0):
        """The front third raised: up in a bow, the neck forward again below the head."""
        def shape(j):
            pitch = np.interp(j, [0, 1, 2, 3, 5, 6, 7, 8, 9], [12, 44, 76, 96, 104, 100, 90, 76, 62])
            return pitch * height - lean * (0.4 + j / 9), sway * j / 9
        return shape

    AIR = 0.40

    def swim(f, n, amp=1.0, slide=0.0): # in the air: the back part hangs in slow vertical and sideways waves
        def shape(j):
            t = (j + 0.5) / NB
            base = np.interp(t, [0, 0.10, 0.28, 0.50, 0.75, 1], [-20, -36, -27, 4, 13, -10])
            return base + amp * (7 + 17 * t) * np.sin(2 * np.pi * (f / n - 1.15 * t)), amp * (18 + 26 * t) * np.sin(2 * np.pi * (f / n - 0.95 * t + 0.2)) + 26 * np.sin(2 * np.pi * 0.9 * t) + slide
        return shape

    def idle(f, air):
        s = 5 * wave(f, 120)
        t = flick(f, 18, 38, 92)
        if air:
            return pose(f, True, (0.03 * wave(f, 120, 0.1), AIR + 0.035 * wave(f, 60), 0), swim(f, 60), stand(7 + 4 * wave(f, 60, 0.3), s * 1.4), 0.9 + 0.1 * wave(f, 60), tongue=t,
                        head=(4 + 3 * wave(f, 60, 0.4), s))
        return pose(f, False, (0, 0, 0), coil(size=1 + 0.02 * wave(f, 60)), stand(3 * wave(f, 60), s), 0.92 + 0.08 * wave(f, 60), tongue=t, head=(4 + 2 * wave(f, 60, 0.2), s))

    def body(f, air, n=60, amp=1.0):
        return swim(f, n, amp) if air else coil()

    def place(f, air, z=0.0, y=0.0):
        return (0, (AIR + 0.035 * wave(f, 60) if air else 0) + y, z)

    def strike(f, air, n=48): # draws back in an S and shoots forward, mouth open
        draw, hit = keys(f, (0, 0), (15, 1), (20, 1), (25, 0)), keys(f, (20, 0), (25, 1), (29, 1), (45, 0))

        def rise(j):
            a = stand()(j)[0]
            back_ = np.interp(j, [0, 2, 4, 6, 8, 9], [20, 92, 132, 118, 62, 34])
            out = np.interp(j, [0, 2, 5, 9], [26, 40, 20, -6])
            return a * (1 - max(draw, hit)) + back_ * draw * (1 - hit) + out * hit, 0
        gape = keys(f, (8, 0), (18, 0.6), (24, 1), (28, 0.35), (36, 0.5), (45, 0))
        return pose(f, air, place(f, air, 0.20 * hit - 0.04 * draw), body(f, air), rise, 1 - 0.45 * hit, gape, head=(4 - 22 * gape * (1 - hit) - 8 * hit, 0))

    def slither(f, air, n=70): # runs low over the ground (or swims through the air) into the target and back
        go = keys(f, (6, 0), (34, 1), (39, 1), (69, 0))
        lay = keys(f, (0, 0), (13, 1), (54, 1), (69, 0))
        ram = keys(f, (28, 0), (35, 1), (44, 0))
        travel = f / 15 * (1 if f < 36 else 1)

        def wind(j):
            t = (j + 0.5) / NB
            a = coil()(j)[1] if not air else swim(f, 70)(j)[1]
            q = 0 if not air else swim(f, 70)(j)[0]
            run = 56 * np.sin(2 * np.pi * (1.9 * t - travel) + 0.0) * min(1, 0.25 + 2.2 * t)
            return q * (1 - lay) + (6 * np.sin(2 * np.pi * (1.1 * t - f / 30)) if air else 0) * lay, a * (1 - lay) + run * lay

        def rise(j):
            t = j / (NF - 1)
            run = 40 * np.sin(-2 * np.pi * (0.72 * t + travel)) * (1 - t) # the head keeps its heading
            low_ = np.interp(j, [0, 5, 7, 9], [2, 6, 26, 12]) + 16 * ram
            return stand()(j)[0] * (1 - lay) + low_ * lay, run * lay
        return pose(f, air, place(f, air, 0.62 * go, -0.16 * lay if air else 0), wind, rise, 1 - 0.8 * lay + 0.4 * ram, 0.7 * ram, head=(4 * (1 - lay) - 8 * ram, 0))

    def tail_whip(f, air, n=60): # the tail comes round the side and sweeps across the front
        k = keys(f, (0, 0), (18, 1), (42, 1), (59, 0))
        sweep = keys(f, (14, 0), (21, -0.25), (30, 1), (36, 1))

        def wind(j):
            t = (j + 0.5) / NB
            a = body(f, air)(j)
            lead = np.interp(t, [0, 0.25, 0.55, 1], [40, 120, 168, 150 + 78 * sweep + 14 * (1 - sweep)])
            up = np.interp(t, [0, 0.35, 0.6, 1], [0, 0, 12, 24]) * (0.4 + 0.6 * np.sin(np.pi * np.clip(sweep, 0, 1))) + (0 if not air else 4)
            return a[0] * (1 - k) + up * k, a[1] * (1 - k) + lead * k
        return pose(f, air, place(f, air, 0.05 * k), wind, stand(-9 * k, 26 * k * (1 - 1.6 * max(sweep, 0))), 1 - 0.4 * k, 0.25 * k, head=(4, 18 * k * (1 - 1.5 * max(sweep, 0))))

    def threat(f, air, n=70): # rises higher, hood wide, hisses and sways
        k = keys(f, (0, 0), (18, 1), (52, 1), (69, 0))
        hiss = keys(f, (20, 0), (28, 1), (48, 1), (56, 0))
        s = 13 * wave(f - 18, 34) * k

        def rise(j):
            a = stand()(j)[0]
            tall = np.interp(j, [0, 1, 2, 6, 8, 9], [58, 82, 92, 96, 88, 70])
            return a * (1 - k) + tall * k, s * j / 9
        p = pose(f, air, place(f, air), body(f, air), rise, 1.0, 0.75 * hiss, tongue=flick(f, 30, 40) * 0.8, head=(4 - 12 * hiss, s))
        for j in (6, 7, 8): # wider than at rest
            for q, x in (("L", 1), ("R", -1)):
                p[f"rib{j}{q}"] = (euler(), v3(x * 0.020 * k * (1 + 0.1 * wave(f, 5) * hiss), 0, 0))
        return p

    def spit(f, air, n=54): # throws its head back and forward, venom from the open mouth
        up, hit = keys(f, (0, 0), (16, 1), (21, 1), (27, 0)), keys(f, (21, 0), (27, 1), (35, 1), (52, 0))
        return pose(f, air, place(f, air, 0.06 * hit), body(f, air), stand(-14 * up + 24 * hit), 1.0, keys(f, (8, 0), (20, 0.8), (27, 1), (35, 1), (46, 0)), head=(4 - 32 * up + 2 * hit, 0))

    def flinch(f, air, n=24):
        k = keys(f, (0, 0), (4, 1), (9, 0.8), (23, 0))
        return pose(f, air, place(f, air, -0.05 * k), body(f, air), stand(-24 * k, 24 * k), 1 - 0.7 * k, 0.5 * k, head=(4 - 22 * k, 30 * k))

    def collapse(f, air, n=70): # the front topples to the side; from the air it falls first
        fall = smooth(2, 26, f) ** 1.7
        k = keys(f, (6, 0), (14, 0.15), (32, 1), (70, 1)) if not air else smooth(8, 34, f)
        bounce = keys(f, (31, 0), (35, 1), (40, 0))

        def wind(j):
            a, b = body(f, air)(j), coil(size=0.80)(j)
            return a[0] * (1 - k), a[1] * (1 - k) + b[1] * k

        def rise(j):
            a = stand(0, 6 * wave(f, 9) * (1 - k))(j)
            return a[0] * (1 - k) + 5 * bounce * (j > 3), a[1] + k * np.interp(j, [0, 3, 6, 9], [18, 62, 40, -14])
        roll = smooth(0.4, 1, k)
        p = pose(f, air, (0, AIR * (1 - fall) if air else 0, 0), wind, rise, 1 - 0.75 * k, 0.32 * k, tongue=0.45 * roll)
        turned(r, p, "head", qmul(quat((0, 1, 0), -14 * k), euler(4 * (1 - k), 0, 38 * roll)))
        return p

    def sleep(f, air, n=90): # wound up tight with the head laid on the coils
        b = wave(f, 90)

        def wind(j):
            t = (j + 0.5) / NB
            if air: # rolled up like a watch spring
                return 0.6 * np.sin(j) - 2, 150 - 34 * j + 0.42 * j * j
            return 0, coil(size=1.04)(j)[1]

        def rise(j):
            if air:
                return np.interp(j, [0, 3, 6, 9], [22, 26, 8, -6]) + b, -26 * j + 1.4 * j * j
            return np.interp(j, [0, 1, 3, 5, 7, 9], [50, 56, 20, -22, -22, -6]) + b * (j < 4), np.interp(j, [0, 3, 6, 9], [0, 60, 122, 160])
        p = pose(f, air, (0, 0.42 + 0.03 * b, 0) if air else (0, 0, 0), wind, rise, 0.0, 0.0)
        turned(r, p, "head", euler(0, 160 if not air else rise(9)[1]))
        return p

    def arrive(f, air, n=58): # unrolls out of its coils and opens its hood
        k = smooth(4, 34, f)
        drop = 1 - smooth(0, 12, f)
        hiss = keys(f, (30, 0), (38, 1), (46, 1), (56, 0))

        def rise(j):
            a = stand(-9 * hiss)(j)
            return a[0] * k + (1 - k) * np.interp(j, [0, 1, 3, 5, 9], [50, 50, 14, -14, -4]), (1 - k) * np.interp(j, [0, 3, 6, 9], [0, 60, 122, 160])
        p = pose(f, air, place(f, air, 0, 0.7 * drop), body(f, air, amp=k if air else 1), rise, k * smooth(20, 34, f), 0.6 * hiss)
        turned(r, p, "head", euler(4 - 12 * hiss, 160 * (1 - k)))
        return p
    out = {}
    for name, frames, fn in (("Idle", 120, idle), ("Strike", 48, strike), ("Slither", 70, slither), ("TailWhip", 60, tail_whip), ("Threat", 70, threat), ("Spit", 54, spit),
                             ("Flinch", 24, flinch), ("Collapse", 70, collapse), ("Sleep", 90, sleep), ("Arrive", 58, arrive)):
        out[name] = (frames, lambda f, n=None, fn=fn: fn(f, False))
        out["Float" + name] = (frames, lambda f, n=None, fn=fn: fn(f, True))
    return out


if __name__ == "__main__":
    r, parts, soft = make()
    build(sys.argv[1], r, parts, clips(r), occluders=soft.distance)
