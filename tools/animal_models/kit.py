"""Builds a rigged, animated and textured animal from code and writes it as a .glb (glTF 2.0) file.

An animal script (armadillo.py and the others) describes:
  - a rig: bones with a rest position each, and no rest rotation, so every pose is in the animal's own axes
    (Y up, facing +Z, +X the animal's left);
  - parts: soft shapes blended from cones and ellipsoids (Soft), or surfaces given by a function (sheet, tube...);
    each part belongs to one or more bones and has a paint function;
  - clips: a function from a frame number to a pose, sampled 30 times a second, as the game runs.

Needs numpy, scipy, scikit-image, Pillow and bpy (Blender as a Python module: it reduces and unwraps the meshes).
"""
import io
import json
import struct

import numpy as np
from PIL import Image
from scipy import ndimage

FPS = 30
UP = np.array([0.0, 1.0, 0.0])


# ---- small maths ----

def v3(*a):
    return np.array(a, dtype=float)


def unit(a):
    a = np.asarray(a, dtype=float)
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-9)


def smooth(a, b, x):
    """0 below a, 1 above b, eased between."""
    t = np.clip((np.asarray(x, dtype=float) - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    a, b, t = np.asarray(a, float), np.asarray(b, float), np.asarray(t, float)
    if t.ndim == 1 and max(a.ndim, b.ndim) >= 1 and (a.shape[-1:] == (3,) or b.shape[-1:] == (3,)):
        t = t[:, None]
    return a * (1 - t) + b * t


def keys(t, *points, loop=None):
    """An eased curve through (time, value) points; values may be numbers or tuples."""
    if loop:
        t = t % loop
    if t <= points[0][0]:
        return np.asarray(points[0][1], float)
    for (t0, a), (t1, b) in zip(points, points[1:]):
        if t <= t1:
            s = smooth(0, 1, (t - t0) / max(t1 - t0, 1e-9))
            return np.asarray(a, float) * (1 - s) + np.asarray(b, float) * s
    return np.asarray(points[-1][1], float)


def quat(axis, degrees):
    axis = unit(axis)
    h = np.radians(degrees) / 2
    return np.array([*(axis * np.sin(h)), np.cos(h)])


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return np.array([aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
                     aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz])


def euler(x=0, y=0, z=0):
    """Degrees: first about Z (roll), then X (nod: positive looks down), then Y (turn: positive to the left)."""
    return qmul(quat((0, 1, 0), y), qmul(quat((1, 0, 0), x), quat((0, 0, 1), z)))


def qmat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def between(a, b):
    """The shortest rotation from direction a to direction b."""
    a, b = unit(a), unit(b)
    d = float(np.dot(a, b))
    if d < -0.9999:
        return quat(np.cross(a, (1, 0, 0) if abs(a[0]) < 0.9 else (0, 1, 0)), 180)
    q = np.array([*np.cross(a, b), 1 + d])
    return q / np.linalg.norm(q)


def _hash(ix, iy, iz, seed):
    h = (ix.astype(np.int64) * 374761393 + iy.astype(np.int64) * 668265263 + iz.astype(np.int64) * 2147483647 + seed * 974634777)
    h = (h ^ (h >> 13)) * 1274126177
    h = h ^ (h >> 16)
    return (h & 0xFFFFFF) / float(0xFFFFFF)


def noise(p, scale=1.0, seed=0):
    """Smooth noise from 0 to 1, about `scale` bumps per unit (a number, or one per axis)."""
    q = np.asarray(p, float) * scale
    i = np.floor(q).astype(np.int64)
    f = q - i
    f = f * f * (3 - 2 * f)
    out = 0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = (f[:, 0] if dx else 1 - f[:, 0]) * (f[:, 1] if dy else 1 - f[:, 1]) * (f[:, 2] if dz else 1 - f[:, 2])
                out = out + w * _hash(i[:, 0] + dx, i[:, 1] + dy, i[:, 2] + dz, seed)
    return out


def fbm(p, scale=1.0, octaves=4, seed=0):
    total, amp, norm = 0, 1.0, 0
    for o in range(octaves):
        total = total + amp * noise(p, np.asarray(scale) * 2 ** o, seed + o)
        norm += amp
        amp *= 0.5
    return total / norm


def cells(p, scale=1.0, seed=0):
    """Cell pattern: (distance to the nearest centre, distance to the cell's edge, a random number for the cell)."""
    q = np.asarray(p, float) * scale
    i = np.floor(q).astype(np.int64)
    best = np.full((len(q), 2), 9.0)
    who = np.zeros(len(q))
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            for dz in (-1, 0, 1):
                c = i + (dx, dy, dz)
                o = np.stack([_hash(c[:, 0], c[:, 1], c[:, 2], seed + k) for k in range(3)], 1)
                d = np.linalg.norm(c + 0.15 + 0.7 * o - q, axis=1)
                nearer = d < best[:, 0]
                best[:, 1] = np.where(nearer, best[:, 0], np.minimum(best[:, 1], d))
                best[:, 0] = np.where(nearer, d, best[:, 0])
                who = np.where(nearer, _hash(c[:, 0], c[:, 1], c[:, 2], seed + 7), who)
    return best[:, 0], best[:, 1] - best[:, 0], who


def hexes(u, v):
    """Hexagons of width 1 over the plane: (distance to the edge, 0 at it and 0.5 in the middle; a random number)."""
    s = np.array([1.0, np.sqrt(3)])
    p = np.stack([u, v], 1)
    a = np.floor(p / s) + 0.5
    b = np.floor((p - s / 2) / s) + 1.0
    da, db = p - a * s, p - b * s
    first = (da ** 2).sum(1) < (db ** 2).sum(1)
    d = np.where(first[:, None], da, db)
    c = np.where(first[:, None], a * 2, b * 2 + 100001)
    q = np.abs(d)
    edge = 0.5 - np.maximum(q[:, 0], q[:, 0] * 0.5 + q[:, 1] * np.sqrt(3) / 2)
    return edge, _hash(np.round(c[:, 0]), np.round(c[:, 1]), np.zeros(len(u)), 3)


# ---- the rig ----

class Rig:
    def __init__(self):
        self.names, self.parent, self.pos = [], [], []

    def add(self, name, parent, pos):
        self.names.append(name)
        self.parent.append(self.names.index(parent) if parent else -1)
        self.pos.append(np.asarray(pos, float))
        return name

    def chain(self, prefix, parent, points):
        for i, p in enumerate(points):
            parent = self.add(f"{prefix}{i}", parent, p)
        return [f"{prefix}{i}" for i in range(len(points))]

    def __getitem__(self, name):
        return self.pos[self.names.index(name)]

    def offset(self, i):
        return self.pos[i] - (self.pos[self.parent[i]] if self.parent[i] >= 0 else 0)

    def steps(self):
        """How many joints lie between each two bones."""
        n = len(self.names)
        d = np.full((n, n), 99)
        for i in range(n):
            d[i, i] = 0
            k = self.parent[i]
            if k >= 0: # parents come first
                d[i, :i] = d[:i, i] = d[k, :i] + 1
        return d

    def solve(self, pose):
        """Where a pose ({bone: rotation, or (rotation, shift)}) puts each bone: rotations, positions."""
        rot, pos = [], []
        for i, name in enumerate(self.names):
            q, t = pose.get(name, (None, None)) if isinstance(pose.get(name), tuple) else (pose.get(name), None)
            r = np.eye(3) if q is None else qmat(q)
            o = self.offset(i) + (0 if t is None else np.asarray(t, float))
            if self.parent[i] < 0:
                rot.append(r)
                pos.append(o)
            else:
                k = self.parent[i]
                rot.append(rot[k] @ r)
                pos.append(pos[k] + rot[k] @ o)
        return rot, pos

    def trail(self, pose, bones, shape, floor=None, inside=False):
        """Lays a chain that is straight at rest: shape(j) gives the bone j's (pitch, yaw) or (pitch, yaw, roll) in
        degrees, as seen from outside (inside: as seen from the bone the chain hangs on). floor(j): the lowest place
        for the far end of bone j."""
        rot, pos = self.solve(pose)
        first = self.names.index(bones[0])
        base = rot[self.parent[first]]
        frame, last, at = base if inside else np.eye(3), base, pos[first]
        for j, name in enumerate(bones):
            i = self.names.index(name)
            step = self.offset(self.names.index(bones[j + 1])) if j + 1 < len(bones) else self.offset(i) if j else UP * 0
            pitch, yaw, roll = (*shape(j), 0)[:3]
            axis = unit(np.cross(step, UP))
            for _ in range(2):
                q = frame @ qmat(quat((0, 1, 0), yaw)) @ qmat(quat(axis, pitch)) @ qmat(quat(unit(step), roll))
                end = at + q @ step
                if floor is None or end[1] >= floor(j) - 1e-6:
                    break
                pitch = np.degrees(np.arcsin(np.clip((floor(j) - at[1]) / np.linalg.norm(step), -1, 1)))
            pose[name] = matq(last.T @ q)
            last, at = q, end
        return at

    def aim(self, pose, bone, tip, target):
        """Turns `bone` in the pose so that the point `tip` (a child bone) lands in the direction of `target`."""
        rot, pos = self.solve(pose)
        i, k = self.names.index(bone), self.names.index(tip)
        q = between(pos[k] - pos[i], np.asarray(target, float) - pos[i])
        parent = rot[self.parent[i]] if self.parent[i] >= 0 else np.eye(3)
        axis = parent.T @ q[:3] # the same turn in the parent's axes
        old = pose.get(bone)
        shift = old[1] if isinstance(old, tuple) else None
        old = old[0] if isinstance(old, tuple) else old
        q = np.array([*axis, q[3]])
        q = q if old is None else qmul(q, old)
        pose[bone] = q if shift is None else (q, shift)

    def reach(self, pose, upper, lower, tip, target, bend):
        """Two-bone limb: puts `tip` at `target` (or as near as it reaches), the joint pushed toward `bend`."""
        rot, pos = self.solve(pose)
        a, b, c = (pos[self.names.index(n)] for n in (upper, lower, tip))
        target = np.asarray(target, float)
        l1, l2 = np.linalg.norm(b - a), np.linalg.norm(c - b)
        d = np.clip(np.linalg.norm(target - a), abs(l1 - l2) + 1e-4, (l1 + l2) * 0.999)
        axis = unit(target - a)
        side = np.asarray(bend, float) - axis * np.dot(bend, axis)
        x = (l1 * l1 - l2 * l2 + d * d) / (2 * d)
        joint = a + axis * x + unit(side) * np.sqrt(max(l1 * l1 - x * x, 0))
        self.aim(pose, upper, lower, joint)
        self.aim(pose, lower, tip, target)


def wave(f, n, shift=0.0):
    """A sine that repeats every n frames; shift: a part of a turn."""
    return np.sin(2 * np.pi * (f / n + shift))


def matq(m):
    """A rotation matrix as a quaternion."""
    k = np.array([[m[0, 0] - m[1, 1] - m[2, 2], 0, 0, 0],
                  [m[0, 1] + m[1, 0], m[1, 1] - m[0, 0] - m[2, 2], 0, 0],
                  [m[0, 2] + m[2, 0], m[1, 2] + m[2, 1], m[2, 2] - m[0, 0] - m[1, 1], 0],
                  [m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1], m[0, 0] + m[1, 1] + m[2, 2]]])
    return np.linalg.eigh(k)[1][:, -1]


def shifted(value):
    return value if isinstance(value, tuple) else (euler() if value is None else value, np.zeros(3))


def blend(k, a, b):
    """The pose k of the way from pose a to pose b."""
    out = {}
    for n in set(a) | set(b):
        (qa, ta), (qb, tb) = shifted(a.get(n)), shifted(b.get(n))
        q = qa * (1 - k) + (qb if np.dot(qa, qb) >= 0 else -qb) * k
        out[n] = (q / np.linalg.norm(q), np.asarray(ta, float) * (1 - k) + np.asarray(tb, float) * k)
    return out


def turned(rig, pose, bone, q):
    """Gives a bone the rotation q as seen from outside, whatever its parents do."""
    rot, _ = rig.solve(pose)
    k = rig.parent[rig.names.index(bone)]
    old = pose.get(bone)
    pose[bone] = matq((rot[k].T if k >= 0 else np.eye(3)) @ qmat(q))
    if isinstance(old, tuple):
        pose[bone] = (pose[bone], old[1])


# ---- parts ----

class Part:
    """verts, faces (triangles), normals, weights (n x bones), paint(ctx) -> colour and height"""

    def __init__(self, name, verts, faces, weights, paint, normals=None, uv=None, mesh="Body", density=1.0):
        self.name, self.verts, self.faces, self.weights = name, np.asarray(verts, float), np.asarray(faces, int), weights
        self.paint, self.uv, self.mesh, self.density = paint, uv, mesh, density
        self.normals = normals if normals is not None else vertex_normals(self.verts, self.faces)


def vertex_normals(v, f):
    n = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
    out = np.zeros_like(v)
    for k in range(3):
        np.add.at(out, f[:, k], n)
    return unit(out)


class Soft:
    """Cones and ellipsoids melted into one skin. Each belongs to a bone and carries it along."""

    def __init__(self, rig):
        self.rig, self.items = rig, []

    def cone(self, a, b, ra, rb, bone, k=0.03, tag=0, flat=None):
        """A capsule from a to b with a radius at each end. flat: (direction, factor) squeezes its section."""
        self.items.append(("cone", v3(*a), v3(*b), ra, rb, bone, k, tag, flat))

    def ball(self, c, r, bone, k=0.03, tag=0, rot=None):
        r = v3(r, r, r) if np.isscalar(r) else v3(*r)
        self.items.append(("ball", v3(*c), qmat(rot) if rot is not None else np.eye(3), r, None, bone, k, tag, None))

    def distance(self, p, each=False):
        """Signed distance (roughly) to the skin; each: also to every shape, with the place along it (0 to 1)."""
        total, ds, ts = None, [], []
        for kind, a, b, ra, rb, bone, k, tag, flat in self.items:
            if kind == "cone":
                ab, q = b - a, p - a
                if flat is not None:
                    d = unit(flat[0])
                    q = q + np.outer(q @ d, d) * (1 / flat[1] - 1)
                t = np.clip((q @ ab) / max(ab @ ab, 1e-9), 0, 1)
                d = np.linalg.norm(q - np.outer(t, ab), axis=1) - (ra + (rb - ra) * t)
            else:
                q = (p - a) @ b
                n = np.linalg.norm(q / ra, axis=1)
                d = n * (n - 1) / np.maximum(np.linalg.norm(q / (ra * ra), axis=1), 1e-9)
                t = np.clip((q[:, 2] / ra[2] + 1) / 2, 0, 1)
            if each:
                ds.append(d)
                ts.append(t)
            if total is None:
                total = d
            elif k < 0: # carved out
                h = np.maximum(-k - np.abs(-d - total), 0) / -k
                total = np.maximum(total, -d) + h * h * -k * 0.25
            else:
                h = np.maximum(k - np.abs(d - total), 0) / k
                total = np.minimum(total, d) - h * h * k * 0.25
        return (total, np.stack(ds, 1), np.stack(ts, 1)) if each else total

    def bounds(self):
        lo, hi = [], []
        for it in self.items:
            if it[6] < 0:
                continue
            r = max(it[3], it[4]) if it[0] == "cone" else float(np.max(it[3]))
            pts = [it[1], it[2]] if it[0] == "cone" else [it[1]]
            lo.append(np.min(pts, 0) - r)
            hi.append(np.max(pts, 0) + r)
        return np.min(lo, 0), np.max(hi, 0)

    def weights(self, p, softness=0.03):
        _, ds, _ = self.distance(p, each=True)
        solid = np.array([it[6] >= 0 for it in self.items])
        ds = np.where(solid[None], ds, 9)
        w = np.exp(-(ds - ds.min(1, keepdims=True)) / softness)
        out = np.zeros((len(p), len(self.rig.names)))
        for i, it in enumerate(self.items):
            if it[6] >= 0:
                out[:, self.rig.names.index(it[5])] += w[:, i]
        out *= self.rig.steps()[out.argmax(1)] <= 2 # a hand that rests near a thigh doesn't follow it
        return out / out.sum(1, keepdims=True)

    def part(self, name, paint, triangles, cell=0.012, softness=0.03, mesh="Body", density=1.0, displace=None):
        from skimage.measure import marching_cubes
        lo, hi = self.bounds()
        lo, hi = lo - cell * 3, hi + cell * 3
        n = np.ceil((hi - lo) / cell).astype(int)
        # a coarse pass finds the blocks near the skin; only those are filled in
        axes = [lo[k] + np.arange(n[k]) * cell for k in range(3)]
        step = 4
        coarse = np.stack(np.meshgrid(*[a[::step] for a in axes], indexing="ij"), -1)
        near = np.abs(self.distance(coarse.reshape(-1, 3)).reshape(coarse.shape[:3])) < cell * step * 2.5
        near = ndimage.binary_dilation(near, iterations=1)
        far = np.repeat(np.repeat(np.repeat(self.distance(coarse.reshape(-1, 3)).reshape(coarse.shape[:3]), step, 0), step, 1), step, 2)
        mask = np.repeat(np.repeat(np.repeat(near, step, 0), step, 1), step, 2)
        field = far[:n[0], :n[1], :n[2]].astype(np.float32)
        ix = np.nonzero(mask[:n[0], :n[1], :n[2]])
        pts = np.stack([axes[k][ix[k]] for k in range(3)], 1)
        out = np.concatenate([self.distance(c) for c in np.array_split(pts, max(1, len(pts) // 200000))])
        field[ix] = out
        verts, faces, _, _ = marching_cubes(field, 0.0, spacing=(cell,) * 3)
        verts = verts + lo
        faces = faces[:, ::-1]
        verts, faces = reduce_mesh(verts, faces, triangles)
        nrm = self.gradient(verts)
        for _ in range(2): # back onto the skin, which the reduction cut corners of
            verts = verts - nrm * np.clip(self.distance(verts), -cell, cell)[:, None]
        nrm = self.gradient(verts)
        fn = np.cross(verts[faces[:, 1]] - verts[faces[:, 0]], verts[faces[:, 2]] - verts[faces[:, 0]])
        if (fn * nrm[faces[:, 0]]).sum() < 0:
            faces = faces[:, ::-1]
        w = self.weights(verts, softness)
        if displace is not None:
            verts = verts + nrm * displace(verts)[:, None]
        soft = self

        def painted(ctx):
            total, ds, ts = soft.distance(ctx.p, each=True)
            solid = np.array([it[6] >= 0 for it in soft.items])
            ds = np.where(solid[None], ds, 9)
            who = ds.argmin(1)
            ctx.tag = np.array([it[7] for it in soft.items])[who]
            ctx.along = ts[np.arange(len(who)), who]
            tags = np.array([it[7] for it in soft.items])
            ctx.near = lambda tag, width=0.02: 0 * ts[:, 0] if not (tags == tag).any() else np.exp(-np.maximum(ds[:, tags == tag].min(1) - ds.min(1), 0) / width)
            dirs = np.stack([unit(it[2] - it[1]) if it[0] == "cone" else v3(0, 0, 1) for it in soft.items])
            ww = np.exp(-(ds - ds.min(1, keepdims=True)) / 0.03)
            ctx.flow = unit(ww @ dirs + 1e-6)
            return paint(ctx)

        return Part(name, verts, faces, w, painted, nrm, mesh=mesh, density=density)

    def gradient(self, p, e=0.002):
        return unit(np.stack([self.distance(p + d) - self.distance(p - d) for d in np.eye(3) * e], 1))


def one_bone(rig, count, bone):
    w = np.zeros((count, len(rig.names)))
    w[:, rig.names.index(bone)] = 1
    return w


def sheet(rig, name, f, nu, nv, weight, paint, thick=0.0, mesh="Body", density=1.0, us=None, vs=None, double=False,
          away=None, inner=True):
    """A surface f(u, v) over the unit square, with a thickness (a lip all round and an inner side).
    double: no thickness, but seen from both sides. inner: whether the inner side is ever seen.
    weight: a bone, or a function (u, v, p) -> weights by bone name. away: a point the outer side looks away from."""
    us = np.linspace(0, 1, nu + 1) if us is None else np.asarray(us)
    vs = np.linspace(0, 1, nv + 1) if vs is None else np.asarray(vs)
    nu, nv = len(us) - 1, len(vs) - 1
    u, v = [a.ravel() for a in np.meshgrid(us, vs, indexing="ij")]
    p = f(u, v)
    e = 1e-3
    n = unit(np.cross(f(np.minimum(u + e, 1), v) - f(np.maximum(u - e, 0), v), f(u, np.minimum(v + e, 1)) - f(u, np.maximum(v - e, 0))))
    idx = np.arange((nu + 1) * (nv + 1)).reshape(nu + 1, nv + 1)
    if away is not None and ((p - np.asarray(away)) * n).sum() < 0:
        n, idx = -n, idx[::-1]
    quads = np.stack([idx[:-1, :-1], idx[1:, :-1], idx[1:, 1:], idx[:-1, 1:]], -1).reshape(-1, 4)
    faces = np.concatenate([quads[:, [0, 1, 2]], quads[:, [0, 2, 3]]])
    side = np.zeros(len(p))
    if thick > 0 or double:
        m = len(p)
        rim = np.concatenate([idx[:, 0], idx[-1, 1:], idx[::-1, -1][1:], idx[0, ::-1][1:]])
        under = p - n * max(thick, 1e-4)
        p2, n2 = np.concatenate([p, under]), np.concatenate([n, -n])
        f2 = [faces, faces[:, ::-1] + m] if inner else [faces]
        a, b = rim[:-1], rim[1:]
        if thick > 0:
            f2 += [np.stack([a, a + m, b + m], 1), np.stack([a, b + m, b], 1)]
        p, n, faces = p2, n2, np.concatenate(f2)
        u, v, side = np.tile(u, 2), np.tile(v, 2), np.concatenate([side, side + 1])
    if callable(weight):
        w = np.zeros((len(p), len(rig.names)))
        for bone, value in weight(u, v, p).items():
            w[:, rig.names.index(bone)] = value
        w /= w.sum(1, keepdims=True)
    else:
        w = one_bone(rig, len(p), weight)
    fn = np.cross(p[faces[:, 1]] - p[faces[:, 0]], p[faces[:, 2]] - p[faces[:, 0]])
    keep = np.linalg.norm(fn, axis=1) > 1e-12
    return Part(name, p, faces[keep], w, paint, n, np.stack([u, v, side], 1), mesh, density)


def tube(rig, name, points, radii, bones, paint, around=8, mesh="Body", density=1.0, squash=1.0, tip=True):
    """A tube along points; bones: one name, or one per point."""
    pts = np.asarray(points, float)
    radii = np.asarray(radii, float)
    t = unit(np.gradient(pts, axis=0))
    ref = UP if abs(t[0] @ UP) < 0.9 else v3(1, 0, 0)
    verts, nrm, uv, bone = [], [], [], []
    side = unit(np.cross(t[0], ref))
    for i in range(len(pts)):
        side = unit(side - t[i] * (side @ t[i]))
        up = np.cross(side, t[i])
        for j in range(around + 1):
            a = 2 * np.pi * j / around
            d = side * np.cos(a) + up * np.sin(a) * squash
            verts.append(pts[i] + d * radii[i])
            nrm.append(unit(side * np.cos(a) + up * np.sin(a) / squash))
            uv.append((i / (len(pts) - 1), j / around, 0))
            bone.append(i)
    idx = np.arange(len(verts)).reshape(len(pts), around + 1)
    q = np.stack([idx[:-1, :-1], idx[1:, :-1], idx[1:, 1:], idx[:-1, 1:]], -1).reshape(-1, 4)
    faces = np.concatenate([q[:, [0, 2, 1]], q[:, [0, 3, 2]]])
    verts, nrm, uv = np.array(verts), np.array(nrm), np.array(uv)
    fn = np.cross(verts[faces[:, 1]] - verts[faces[:, 0]], verts[faces[:, 2]] - verts[faces[:, 0]])
    if (fn * nrm[faces[:, 0]]).sum() < 0:
        faces = faces[:, ::-1]
    ends = []
    for i, d in ((0, -1), (len(pts) - 1, 1)):
        if radii[i] > 1e-3 and (tip or i == 0):
            c = len(verts)
            verts = np.concatenate([verts, [pts[i] + t[i] * d * radii[i] * 0.5]])
            nrm = np.concatenate([nrm, [t[i] * d]])
            uv = np.concatenate([uv, [(i / (len(pts) - 1), 0.5, 0)]])
            bone.append(i)
            for j in range(around):
                tri = (idx[i, j], idx[i, j + 1], c)
                fnn = np.cross(verts[tri[1]] - verts[tri[0]], verts[tri[2]] - verts[tri[0]])
                ends.append(tri if fnn @ t[i] * d > 0 else tri[::-1])
    if ends:
        faces = np.concatenate([faces, ends])
    fn = np.cross(verts[faces[:, 1]] - verts[faces[:, 0]], verts[faces[:, 2]] - verts[faces[:, 0]])
    faces = faces[np.linalg.norm(fn, axis=1) > 1e-12]
    w = np.zeros((len(verts), len(rig.names)))
    names = [bones] * len(pts) if isinstance(bones, str) else bones
    for i, b in enumerate(bone):
        for name_, value in (names[b].items() if isinstance(names[b], dict) else [(names[b], 1.0)]):
            w[i, rig.names.index(name_)] += value
    return Part(name, verts, faces, w, paint, nrm, uv, mesh, density)


def sphere(rig, name, c, r, bone, paint, n=10, mesh="Body", density=1.0, rot=None):
    r = np.array([r, r, r]) if np.isscalar(r) else np.asarray(r, float)
    m = np.eye(3) if rot is None else qmat(rot)

    def f(u, v):
        a, b = u * 2 * np.pi, (v - 0.5) * np.pi
        return np.asarray(c) + (np.stack([np.sin(a) * np.cos(b), np.sin(b), np.cos(a) * np.cos(b)], 1) * r) @ m.T
    part = sheet(rig, name, f, n * 2, n, bone, paint, mesh=mesh, density=density)
    part.normals = unit(((part.verts - np.asarray(c)) @ m / (r * r)) @ m.T)
    return part


def reduce_mesh(verts, faces, triangles):
    import bpy
    me = bpy.data.meshes.new("m")
    me.from_pydata(verts.tolist(), [], faces.tolist())
    ob = bpy.data.objects.new("m", me)
    bpy.context.scene.collection.objects.link(ob)
    if len(faces) > triangles:
        mod = ob.modifiers.new("d", "DECIMATE")
        mod.ratio = triangles / len(faces)
        mod.use_collapse_triangulate = True
    ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    ev.calc_loop_triangles()
    v = np.array([p.co[:] for p in ev.vertices])
    f = np.array([t.vertices[:] for t in ev.loop_triangles])
    bpy.data.objects.remove(ob)
    bpy.data.meshes.remove(me)
    return v, f


# ---- texture ----

class Ctx:
    pass


def unwrap(parts, margin=0.004):
    """Lays every part's triangles out on one square, by Blender's smart projection. Returns uv per corner."""
    import bpy
    offset, vs, fs, dens = 0, [], [], []
    for i, p in enumerate(parts):
        vs.append(p.verts * p.density + v3(50.0 * i, 0, 0)) # apart, and larger where more detail is wanted
        fs.append(p.faces + offset)
        offset += len(p.verts)
    v, f = np.concatenate(vs), np.concatenate(fs)
    me = bpy.data.meshes.new("uv")
    me.from_pydata(v.tolist(), [], f.tolist())
    ob = bpy.data.objects.new("uv", me)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    me.uv_layers.new(name="uv")
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=np.radians(66), island_margin=margin, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    data = np.zeros(len(me.loops) * 2)
    me.uv_layers[0].data.foreach_get("uv", data)
    start = np.zeros(len(me.polygons), int)
    me.polygons.foreach_get("loop_start", start)
    loopv = np.zeros(len(me.loops), int)
    me.loops.foreach_get("vertex_index", loopv)
    data = data.reshape(-1, 2)
    corner = data[start[:, None] + np.arange(3)[None]]
    assert (loopv[start[:, None] + np.arange(3)[None]] == f).all(), "Blender reordered the triangles"
    bpy.data.objects.remove(ob)
    corner = corner - corner.reshape(-1, 2).min(0)
    corner = corner / corner.max() * 0.998 + 0.001
    return corner


def bake(parts, corner, size, occluders, light=(0.3, 0.8, 0.5), ao=0.5, ao_reach=0.12):
    """Paints the texture: each part's colours, its height as shading, and the darkness of folds and corners."""
    tri_v, tri_n, tri_uv, tri_part = [], [], [], []
    for i, p in enumerate(parts):
        tri_v.append(p.verts[p.faces])
        tri_n.append(p.normals[p.faces])
        tri_uv.append((p.uv if p.uv is not None else np.zeros((len(p.verts), 3)))[p.faces])
        tri_part.append(np.full(len(p.faces), i))
    tri_v, tri_n, tri_uv, tri_part = (np.concatenate(a) for a in (tri_v, tri_n, tri_uv, tri_part))
    pos = np.zeros((size, size, 3))
    nrm = np.zeros((size, size, 3))
    sur = np.zeros((size, size, 3))
    who = np.full((size, size), -1)
    px = np.stack([corner[..., 0], 1 - corner[..., 1]], -1) * size - 0.5
    lo = np.floor(px.min(1)).astype(int)
    hi = np.ceil(px.max(1)).astype(int) + 1
    for t in range(len(px)):
        x0, y0 = np.maximum(lo[t], 0)
        x1, y1 = np.minimum(hi[t], size)
        if x1 <= x0 or y1 <= y0:
            continue
        a, b, c = px[t]
        det = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(det) < 1e-9:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1), np.arange(y0, y1))
        wb = ((gx - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (gy - a[1])) / det
        wc = ((b[0] - a[0]) * (gy - a[1]) - (gx - a[0]) * (b[1] - a[1])) / det
        wa = 1 - wb - wc
        inside = (wa > -0.02) & (wb > -0.02) & (wc > -0.02)
        w = np.stack([wa[inside], wb[inside], wc[inside]], 1)
        yy, xx = gy[inside], gx[inside]
        pos[yy, xx] = w @ tri_v[t]
        nrm[yy, xx] = w @ tri_n[t]
        sur[yy, xx] = w @ tri_uv[t]
        who[yy, xx] = tri_part[t]
    nrm = unit(nrm)
    rgb = np.zeros((size, size, 3))
    height = np.zeros((size, size))
    for i, p in enumerate(parts):
        m = who == i
        if not m.any():
            continue
        ctx = Ctx()
        ctx.p, ctx.n, ctx.u, ctx.v, ctx.inside = pos[m], nrm[m], sur[m][:, 0], sur[m][:, 1], sur[m][:, 2]
        out = p.paint(ctx)
        colour, h = out if isinstance(out, tuple) else (out, None)
        rgb[m] = colour
        if h is not None:
            height[m] = h
    # the height's slope on the surface turns the normal, and that changes how much light arrives
    shade = np.ones((size, size))
    grads = []
    for axis in (1, 0):
        dp = np.roll(pos, -1, axis) - np.roll(pos, 1, axis)
        dh = np.roll(height, -1, axis) - np.roll(height, 1, axis)
        ok = (np.roll(who, -1, axis) == who) & (np.roll(who, 1, axis) == who) & (np.linalg.norm(dp, axis=-1) < 0.05)
        grads.append((np.where(ok[..., None], dp, 0), np.where(ok, dh, 0), ok))
    (dx, hx, okx), (dy, hy, oky) = grads
    e, f, g = (dx * dx).sum(-1), (dx * dy).sum(-1), (dy * dy).sum(-1)
    det = e * g - f * f
    good = okx & oky & (det > 1e-18)
    det = np.where(good, det, 1)
    grad = (dx * ((g * hx - f * hy) / det)[..., None] + dy * ((e * hy - f * hx) / det)[..., None]) * good[..., None]
    size_ = np.linalg.norm(grad, axis=-1, keepdims=True)
    grad = grad / np.maximum(1, size_ / 1.5)
    bent = unit(nrm - grad)
    l = unit(light)
    base = 0.55 + 0.45 * (nrm @ l)
    lit = 0.55 + 0.45 * (bent @ l)
    shade = np.clip(lit / np.maximum(base, 0.25), 0.45, 1.6)
    m = who >= 0
    if occluders is not None and ao > 0:
        p, n = pos[m], nrm[m]
        dark = np.zeros(len(p))
        for k in (0.25, 0.5, 1.0):
            d = occluders(p + n * ao_reach * k)
            dark += np.clip(1 - d / (ao_reach * k), 0, 1) / 3
        shade[m] *= 1 - ao * np.clip(dark, 0, 1)
    rgb = np.clip(rgb * shade[..., None], 0, 1)
    near = ndimage.distance_transform_edt(who < 0, return_distances=False, return_indices=True)
    rgb = rgb[near[0], near[1]]
    return Image.fromarray((rgb * 255 + 0.5).astype(np.uint8), "RGB")


# ---- .glb ----

def write_glb(path, rig, parts, corner, image, clips, extras=None, quality=92):
    """parts are gathered by their mesh name, each one a node of its own; clips: {name: (frames, pose function)}."""
    blob, views, accessors = bytearray(), [], []

    def view(data, target=None):
        while len(blob) % 4:
            blob.append(0)
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data), **({"target": target} if target else {})})
        blob.extend(data)
        return len(views) - 1

    def accessor(a, kind, ctype, target=None, bounds=False):
        a = np.ascontiguousarray(a)
        entry = {"bufferView": view(a.tobytes(), target), "componentType": ctype, "count": len(a), "type": kind}
        if bounds:
            entry["min"], entry["max"] = np.atleast_1d(a.min(0)).tolist(), np.atleast_1d(a.max(0)).tolist()
        accessors.append(entry)
        return len(accessors) - 1

    F, S = 5126, 5123
    joints = len(rig.names)
    nodes = [{"name": n, "translation": rig.offset(i).round(6).tolist()} for i, n in enumerate(rig.names)]
    for i, k in enumerate(rig.parent):
        if k >= 0:
            nodes[k].setdefault("children", []).append(i)
    inverse = np.tile(np.eye(4, dtype=np.float32), (joints, 1, 1))
    inverse[:, 3, :3] = -np.array(rig.pos) # (column major)
    skin = {"joints": list(range(joints)), "inverseBindMatrices": accessor(inverse.reshape(joints, 16).astype(np.float32), "MAT4", F)}
    starts = np.cumsum([0] + [len(p.faces) for p in parts])
    meshes, roots, triangles = [], [i for i, k in enumerate(rig.parent) if k < 0], 0
    for name in dict.fromkeys(p.mesh for p in parts):
        v, n, t, w = [], [], [], []
        for i, p in enumerate(parts):
            if p.mesh != name:
                continue
            v.append(p.verts[p.faces].reshape(-1, 3))
            n.append(p.normals[p.faces].reshape(-1, 3))
            w.append(p.weights[p.faces].reshape(-1, joints))
            c = corner[starts[i]:starts[i + 1]].reshape(-1, 2)
            t.append(np.stack([c[:, 0], 1 - c[:, 1]], 1))
        v, n, t, w = (np.concatenate(a) for a in (v, n, t, w))
        top = np.argsort(-w, axis=1)[:, :4]
        tw = np.take_along_axis(w, top, 1)
        tw[tw < 0.02] = 0
        tw /= tw.sum(1, keepdims=True)
        top[tw == 0] = 0
        whole = np.concatenate([v, n, t, tw, top], 1).round(5)
        _, first, index = np.unique(whole, axis=0, return_index=True, return_inverse=True)
        order = np.argsort(first) # in drawing order, which keeps neighbours together
        rank = np.empty_like(order)
        rank[order] = np.arange(len(order))
        first, index = first[order], rank[index.ravel()]
        triangles += len(index) // 3
        meshes.append({"name": name, "primitives": [{"attributes": {
            "POSITION": accessor(v[first].astype(np.float32), "VEC3", F, 34962, True),
            "NORMAL": accessor(n[first].astype(np.float32), "VEC3", F, 34962),
            "TEXCOORD_0": accessor(t[first].astype(np.float32), "VEC2", F, 34962),
            "JOINTS_0": accessor(top[first].astype(np.uint16), "VEC4", S, 34962),
            "WEIGHTS_0": accessor(tw[first].astype(np.float32), "VEC4", F, 34962)},
            "indices": accessor(index.astype(np.uint16) if len(first) < 65536 else index.astype(np.uint32), "SCALAR",
                                S if len(first) < 65536 else 5125, 34963), "material": 0}]})
        nodes.append({"name": name, "mesh": len(meshes) - 1, "skin": 0})
        roots.append(len(nodes) - 1)
    animations = []
    for name, (frames, f) in clips.items():
        times = accessor((np.arange(frames) / FPS).astype(np.float32), "SCALAR", F, bounds=True)
        q = np.tile(np.array([0, 0, 0, 1.0]), (frames, joints, 1))
        t = np.tile(np.array([rig.offset(i) for i in range(joints)]), (frames, 1, 1))
        for k in range(frames):
            for bone, value in f(k).items():
                i = rig.names.index(bone)
                if isinstance(value, tuple):
                    t[k, i] += np.asarray(value[1], float)
                    value = value[0]
                if value is not None:
                    q[k, i] = value
        for k in range(1, frames): # the short way round from frame to frame
            flip = (q[k] * q[k - 1]).sum(-1) < 0
            q[k][flip] *= -1
        channels, samplers = [], []

        def track(i, what, data, kind):
            still = np.abs(data - data[0]).max() < 1e-5
            samplers.append({"input": times if not still else accessor(np.zeros(1, np.float32), "SCALAR", F, bounds=True),
                             "output": accessor((data[:1] if still else data).astype(np.float32), kind, F), "interpolation": "LINEAR"})
            channels.append({"sampler": len(samplers) - 1, "target": {"node": i, "path": what}})
        for i in range(joints):
            if np.abs(q[:, i] - (0, 0, 0, 1)).max() > 1e-5:
                track(i, "rotation", q[:, i], "VEC4")
            if np.abs(t[:, i] - rig.offset(i)).max() > 1e-6:
                track(i, "translation", t[:, i], "VEC3")
        if not channels:
            track(0, "rotation", q[:, 0], "VEC4")
        animations.append({"name": name, "channels": channels, "samplers": samplers, "extras": {"frames": frames}})
    buf = io.BytesIO()
    image.save(buf, "JPEG", quality=quality, subsampling=0)
    picture = view(buf.getvalue())
    gltf = {"asset": {"version": "2.0", "generator": "diaulos tools/animal_models"}, "scene": 0, "scenes": [{"nodes": roots}],
            "nodes": nodes, "meshes": meshes, "skins": [skin], "animations": animations,
            "materials": [{"name": "Skin", "pbrMetallicRoughness": {"baseColorTexture": {"index": 0}, "metallicFactor": 0,
                                                                     "roughnessFactor": 0.75}}],
            "textures": [{"source": 0, "sampler": 0}], "samplers": [{"magFilter": 9729, "minFilter": 9729}],
            "images": [{"bufferView": picture, "mimeType": "image/jpeg"}],
            "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
    if extras:
        gltf["asset"]["extras"] = extras
    text = json.dumps(gltf, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    blob += b"\0" * (-len(blob) % 4)
    gltf["buffers"][0]["byteLength"] = len(blob)
    with open(path, "wb") as f:
        f.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(text) + 8 + len(blob)))
        f.write(struct.pack("<II", len(text), 0x4E4F534A) + text)
        f.write(struct.pack("<II", len(blob), 0x004E4942) + bytes(blob))
    print(f"{path}: {triangles} triangles, {len(rig.names)} bones, {len(clips)} clips, {(28 + len(text) + len(blob)) / 1e6:.2f} MB")


def build(path, rig, parts, clips, size=1024, occluders=None, **options):
    corner = unwrap(parts)
    image = bake(parts, corner, size, occluders, **options)
    write_glb(path, rig, parts, corner, image, clips)
    return image
