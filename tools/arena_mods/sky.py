"""Paints the sky of the reflective-water arena: a daylight gradient with a thin layer of fair-weather clouds, ray-marched
through procedural noise. Everything is generated here, nothing is taken from another work.
Usage: python3 sky.py out.png [width]   (full turn wide, horizon at the bottom row, zenith at the top)"""
import sys
import numpy as np
from concurrent.futures import ProcessPoolExecutor
from PIL import Image
from scipy.ndimage import map_coordinates, zoom

W = int(sys.argv[2]) if len(sys.argv) > 2 else 8192
H = W // 8  # 45 degrees per W/8 pixels around, 90 degrees over H up
STEPS, SUN_STEPS = 28, 3
BASE, TOP = 1.0, 1.32       # cloud layer, in units of its own height
SUN = np.array([0.50, 0.62, -0.60], np.float32); SUN /= np.linalg.norm(SUN)
rng = np.random.default_rng(20261223)

def tile_noise(n, octaves, first, gain=0.55):
    """Periodic 3D noise of n^3 cells."""
    out = np.zeros((n, n, n), np.float32); amp = 1.0; f = first
    for _ in range(octaves):
        g = rng.random((f, f, f)).astype(np.float32)
        out += amp * zoom(g, n / f, order=3, mode='grid-wrap', grid_mode=True)[:n, :n, :n]
        amp *= gain; f *= 2
    out -= out.min(); return out / out.max()

shape = tile_noise(128, 4, 4)
detail = tile_noise(64, 3, 8)
cover = tile_noise(64, 3, 3)[0]

def density(x, y, z):
    h = (y - BASE) / (TOP - BASE)
    s = map_coordinates(shape, [z * 36 % 128, h * 26 % 128, x * 36 % 128], order=1, mode='grid-wrap')
    c = map_coordinates(cover, [z * 7 % 64, x * 7 % 64], order=1, mode='grid-wrap')
    d = map_coordinates(detail, [z * 96 % 64, h * 30 % 64, x * 96 % 64], order=1, mode='grid-wrap')
    profile = np.clip(h / 0.12, 0, 1) * np.clip((1 - h) / 0.75, 0, 1) ** 0.6
    v = s * 0.72 + c * 0.55 - 0.715 + 0.10 * (profile - 1) - 0.13 * (1 - d) 
    return np.clip(v * 5.5, 0, 1) * profile

def rows(r):
    el = (H - 0.5 - np.arange(*r, dtype=np.float32)) / H * np.pi / 2
    az = (np.arange(W, dtype=np.float32) + 0.5) / W * 2 * np.pi
    el, az = np.meshgrid(el, az, indexing='ij')
    d = np.stack([np.cos(el) * np.sin(az), np.sin(el), np.cos(el) * np.cos(az)], -1).reshape(-1, 3).astype(np.float32)
    up = d[:, 1:2]
    # clear sky
    t = np.clip(up, 0, 1) ** 0.55
    horizon = np.array([0.80, 0.89, 0.945]); mid = np.array([0.43, 0.67, 0.90]); zenith = np.array([0.17, 0.41, 0.74])
    sky = np.where(t < 0.5, horizon + (mid - horizon) * (t * 2), mid + (zenith - mid) * (t * 2 - 1))
    mu = np.clip(d @ SUN, -1, 1)[:, None]
    sky = sky + np.array([1.0, 0.93, 0.80]) * (0.16 * np.clip(mu, 0, 1) ** 40 + 0.13 * np.clip(mu, 0, 1) ** 5)
    # clouds: a curved layer, so they sink toward the horizon
    R = 60.0
    def dist(h): b = up[:, 0] * R; return -b + np.sqrt(b * b + 2 * R * h + h * h)
    a, b = dist(BASE), dist(TOP)
    seg = (b - a) / STEPS
    trans = np.ones(len(d), np.float32); light = np.zeros(len(d), np.float32)
    jitter = (np.modf(np.sin(np.arange(len(d)) * 12.9898 + r[0]) * 43758.5453)[0] + 1) % 1
    for i in range(STEPS):
        s = a + seg * (i + jitter)
        p = d * s[:, None]; hh = np.sqrt(p[:, 0] ** 2 + p[:, 2] ** 2 + (p[:, 1] + R) ** 2) - R
        den = density(p[:, 0], hh, p[:, 2])
        on = np.nonzero(den > 0.004)[0]
        if not len(on): continue
        q = p[on]; shade = np.zeros(len(on), np.float32)
        for k in range(1, SUN_STEPS + 1):
            o = 0.045 * k * k * 0.6
            shade += density(q[:, 0] + SUN[0] * o, hh[on] + SUN[1] * o, q[:, 2] + SUN[2] * o) * o
        lum = 0.56 + 0.44 * np.exp(-shade * 11) + 0.10 * (hh[on] - BASE) / (TOP - BASE)
        alpha = 1 - np.exp(-den[on] * np.minimum(seg[on], 0.10) * 20)
        light[on] += trans[on] * alpha * lum; trans[on] *= 1 - alpha
    op = (1 - trans)[:, None]
    lum = (light / np.maximum(1 - trans, 1e-4))[:, None]
    shadow = np.array([0.74, 0.80, 0.885]); lit = np.array([1.0, 0.985, 0.96])
    cloud = shadow + (lit - shadow) * np.clip((lum - 0.48) / 0.52, 0, 1)
    haze = np.exp(-a / 13.0)[:, None]     # far clouds melt into the horizon
    out = sky * (1 - op * haze * 0.93) + cloud * op * haze * 0.93
    return out.reshape(r[1] - r[0], W, 3)

step = 16
with ProcessPoolExecutor(4) as ex:
    img = np.concatenate(list(ex.map(rows, [(y, min(H, y + step)) for y in range(0, H, step)])))
img = np.clip(img * 255 + rng.random(img.shape) - 0.5, 0, 255).astype(np.uint8)
Image.fromarray(img).save(sys.argv[1])
