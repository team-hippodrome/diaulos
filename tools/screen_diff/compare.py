#!/usr/bin/env python3 -I
"""Scores the port's pictures against ares's and writes a ranked report.

Usage: tools/screen_diff/compare.py <report dir> <run dir> [<run dir> ...] [--timing-window FRAMES]   (run dirs from tools/screen_diff/run.py)
       tools/screen_diff/compare.py --rescore <report dir> [...]   recompute the numbers from the report's cmp pictures
                                                                     (after a change here; ares's frames not needed)

Needs numpy and Pillow (pip install numpy pillow).

For each checkpoint both pictures are brought to the N64's 320x240 (box filter: ares's 640x480 VI output, the port's
640x480 frame), then the port picture is compared with each ares frame in the checkpoint's window and the closest one
is kept (its offset in frames is reported: a consistent offset is timing drift, not rendering). Both pictures are
blurred slightly first (see load()), so the VI filter and dither of ares do not count. Per checkpoint:
  score   mean absolute RGB difference, 0-255 (the ranking)
  bad%    pixels where some channel differs by more than 32
  bias    mean signed difference port - ares per channel (a uniform color or brightness shift shows here)
  shift   the whole-picture offset (dx, dy within 4 pixels) that fits best, and how much of the score it removes
  detail  edge energy of the port relative to ares (< 1: blurrier or missing detail, > 1: extra or sharper detail)
  lit     the score once a smooth lighting difference is taken out (see lit_score()), without the 4-pixel border:
          a floor or wall lit a little differently, or a picture slightly brighter overall, is close to the floor
          here, while missing or extra things, other shapes, other cameras and timing stay
  cells   the worst cells of an 8x6 grid (where on the screen the difference is)
  hints   short guesses from the numbers above (offset, color shift, missing/extra content, blur, timing)
A 640x480 port picture (run.py's default) is compared with ares's 240-line field one field at a time and as averaged
line pairs, whichever is closest (see load()).
Writes <report dir>/report.md and report.json (worst first), and <report dir>/cmp/<run>__<label>.png: port | ares |
difference (red where they differ, over a gray copy of ares), 2x size.
"""
import json, os, re, sys
from functools import lru_cache

import numpy as np
from PIL import Image, ImageFilter

W, H = 320, 240
BAD = 32
GRID_X, GRID_Y = 8, 6


BLUR = 1.0  # see load()

# ares's video output is black in a frame around the picture (N64 pixels left, right, top, bottom): on every screen,
# menus too, so the VI / overscan and not the game; the port draws to the edges. Scores and difference pictures take
# that frame from ares on both sides (one pixel wider for the blurred pictures, whose edge the blur spreads).
VI_BORDER = (4, 4, 1, 3)


def unborder(p, a, grow=1):
    """p with ares's black frame (VI_BORDER) copied from a"""
    l, r, t, b = (n + grow for n in VI_BORDER)
    p = p.copy()
    p[:, :l], p[:, W - r:], p[:t], p[H - b:] = a[:, :l], a[:, W - r:], a[:t], a[H - b:]
    return p


def load(path, blur=True, field=None):
    """The picture at 320x240. With blur, also softened a little (Gaussian, radius BLUR): ares shows the frame through
    the VI's dither and horizontal resampling filter and the port does not, which alone makes every edge and every
    textured background differ by a few levels (about 10 points of score on every screen in the first run); the blur
    removes that floor and keeps what matters (missing or extra things, wrong colors, offsets).
    field 0 or 1 takes only the even or odd rows of a 480-line picture first: ares_ref writes one 240-line field of
    the N64's 480-line interlaced picture (Zero draws its menus and text at 640x480), so a 640x480 port picture is
    compared one field at a time (see fields()); halving it to 240 lines instead would blend two fields and smear the
    small font.
    field "pairs0" averages lines 2n and 2n+1 instead ("pairs1": 2n+1 and 2n+2). Stadium 2 draws most screens at
    320x240, where an edge half an N64 line thin (a 0.5-pixel line, the lower edge of a quad at y + 0.5: the Poke Cup
    entry grid, every panel border) covers half a pixel and the RDP blends it with what is below (ares: gray). The port
    draws such an edge at 640x480 as one whole line in one field and nothing in the other, so either field alone puts a
    black or missing line along every border, while the line pair holds the same blend as the N64 pixel. Its 640x480
    screens (the Academy's library) are shown by ares's VI as a field that is resampled across lines, which the pairs
    also match better than one field."""
    with Image.open(path) as source:
        im = source.convert("RGB")
    if field in ("pairs0", "pairs1") and im.size[1] == 2 * H:
        rows = np.asarray(im, dtype=np.uint16)
        if field == "pairs1":
            rows = np.concatenate([rows[1:], rows[-1:]])
        im = Image.fromarray(((rows[0::2] + rows[1::2] + 1) // 2).astype(np.uint8))
    elif field is not None and im.size[1] == 2 * H:
        im = Image.fromarray(np.asarray(im)[field::2])
    if im.size != (W, H):
        im = im.resize((W, H), Image.BOX)
    if blur and BLUR > 0:
        im = im.filter(ImageFilter.GaussianBlur(BLUR))
    return np.asarray(im, dtype=np.int16)


def fields(path):
    """The port picture as candidates to compare with an ares field: both fields of a 480-line picture (the port draws
    a full frame, ares shows the field of the moment, and which one that is changes from frame to frame) and both
    pairings of its lines averaged (see load()), or the picture itself."""
    with Image.open(path) as source:
        interlaced = source.size[1] == 2 * H
    if interlaced:
        return [(f, load(path, field=f)) for f in (0, 1, "pairs0", "pairs1")]
    return [(None, load(path))]


def edges(a):
    g = a.mean(axis=2)
    return np.abs(np.diff(g, axis=0)).sum() + np.abs(np.diff(g, axis=1)).sum()


def best_shift(p, a, r=4):
    best = (0, 0, np.abs(p - a).mean())
    for dy in range(-r, r + 1):
        for dx in range(-r, r + 1):
            if dx == 0 and dy == 0:
                continue
            ps = p[max(0, dy):H + min(0, dy), max(0, dx):W + min(0, dx)]
            as_ = a[max(0, -dy):H + min(0, -dy), max(0, -dx):W + min(0, -dx)]
            m = np.abs(ps - as_)[r:-r or None, r:-r or None].mean()
            if m < best[2]:
                best = (dx, dy, m)
    return best


LIT_CELL = 40  # see lit_score()
LIT_BORDER = 4


def lit_score(p, a):
    """The score with a smooth lighting difference taken out. The signed difference port - ares is summarized by its
    median in each 40x40 cell (8x6 cells), that field is smoothed back to full size (bilinear) and subtracted, and
    what is left is scored inside a 4-pixel border (the two sides crop the picture's edge differently). A difference
    smaller than about half a cell (a missing rock, a misplaced streak) or with edges of its own (another camera, a
    missing model) keeps its score; a gentle gradient or brightness offset over the whole floor does not count. A
    smooth tint over most of the screen (a light wash) is also taken out: the raw score and the color-shift hint
    still show it."""
    d = (p - a).astype(np.float32)
    gh, gw = H // LIT_CELL, W // LIT_CELL
    cells = d.reshape(gh, LIT_CELL, gw, LIT_CELL, 3).transpose(0, 2, 1, 3, 4).reshape(gh, gw, -1, 3)
    med = np.median(cells, axis=2)
    field = np.stack([np.asarray(Image.fromarray(med[..., c], "F").resize((W, H), Image.BILINEAR)) for c in range(3)],
                     axis=2)
    b = LIT_BORDER
    return float(np.abs(d - field)[b:-b, b:-b].mean())


def heat(p, a):
    d = np.abs(p - a).max(axis=2).astype(np.float32)
    gray = a.mean(axis=2, keepdims=True).repeat(3, axis=2) * 0.45
    t = np.clip(d / 96.0, 0, 1)[..., None]
    red = np.zeros_like(gray)
    red[..., 0] = 255
    red[..., 1] = 40
    out = gray * (1 - t) + red * t
    out[d <= 8] = gray[d <= 8]
    return out.astype(np.uint8)


def analyze(p, a):
    diff = np.abs(p - a)
    score = float(diff.mean())
    lit = lit_score(p, a)
    bad = float((diff.max(axis=2) > BAD).mean() * 100)
    bias = [float(x) for x in (p - a).reshape(-1, 3).mean(axis=0)]
    dx, dy, shifted = best_shift(p, a)
    ep, ea = edges(p), edges(a)
    detail = float(ep / ea) if ea > 0 else (1.0 if ep == 0 else 9.99)
    cells = []
    cw, ch = W // GRID_X, H // GRID_Y
    m = diff.max(axis=2) > BAD
    for gy in range(GRID_Y):
        for gx in range(GRID_X):
            cells.append((float(m[gy * ch:(gy + 1) * ch, gx * cw:(gx + 1) * cw].mean() * 100), gx, gy))
    cells.sort(reverse=True)
    hints = []
    if score > 1 and shifted < score * 0.6 and (dx or dy):
        hints.append("offset %+d,%+d px" % (dx, dy))
    if max(abs(b) for b in bias) > 6 and np.std(p - a) < 1.5 * max(abs(b) for b in bias) + 8:
        hints.append("color shift %+.0f/%+.0f/%+.0f" % tuple(bias))
    pm, am = p.max(axis=2) < 12, a.max(axis=2) < 12
    if (pm & ~am).mean() > 0.05:
        hints.append("black where ares draws (%.0f%%)" % ((pm & ~am).mean() * 100))
    if (am & ~pm).mean() > 0.05:
        hints.append("drawn where ares is black (%.0f%%)" % ((am & ~pm).mean() * 100))
    if score > 7 and lit < score * 0.6:
        hints.append("mostly smooth lighting (lit %.1f)" % lit)
    if detail < 0.75:
        hints.append("less detail (%.2f)" % detail)
    elif detail > 1.33:
        hints.append("more detail (%.2f)" % detail)
    spread = sum(1 for c in cells if c[0] > 10)
    if bad > 1:
        hints.append("local (%d cells)" % spread if spread <= 6 else "whole screen (%d cells)" % spread)
    return dict(score=round(score, 2), lit=round(lit, 2), bad=round(bad, 2), bias=[round(b, 1) for b in bias],
                shift=[dx, dy], shift_score=round(float(shifted), 2), detail=round(detail, 3),
                cells=[[gx, gy, round(v, 1)] for v, gx, gy in cells[:4] if v > 0], hints=hints)


def compare_run(run, cmp_dir, timing_window=0):
    name = os.path.basename(os.path.normpath(run))
    shots = []
    with open(os.path.join(run, "route.txt")) as f:
        route_lines = f.readlines()
    for line in route_lines:
        p = line.split()
        if p[0] == "shot":
            shots.append((int(p[1]), p[2]))
    # Keep timing searches within one move/turn, never another move or its hit turn.
    groups = {}
    for _, label in shots:
        group = re.sub(r"_[0-9]+$", "", label)
        folder = os.path.join(run, "ares", label)
        if os.path.isdir(folder):
            for f in os.listdir(folder):
                if re.fullmatch(r"f_[0-9]+\.(?:png|ppm)", f):
                    groups.setdefault(group, {})[int(f[2:-4])] = os.path.join(folder, f)
    cached_load = lru_cache(maxsize=96)(load)
    rows = []
    for k, (frame, label) in enumerate(shots):
        pp = os.path.join(run, "port", label + ".ppm")
        ad = os.path.join(run, "ares", label)
        row = dict(run=name, label=label, order=k, frame=frame)
        afiles = sorted(f for f in os.listdir(ad) if f.endswith((".ppm", ".png"))) if os.path.isdir(ad) else []
        if not os.path.exists(pp) or not afiles:
            row.update(score=None, missing="port" if not os.path.exists(pp) else "ares")
            rows.append(row)
            continue
        cands = fields(pp)
        best = None
        candidates = {int(f[2:-4]): os.path.join(ad, f) for f in afiles}
        if timing_window:
            group = re.sub(r"_[0-9]+$", "", label)
            for n, path in groups.get(group, {}).items():
                if abs(n - 1 - frame) <= timing_window:
                    candidates.setdefault(n, path)
        nominal_best = None
        nominal_paths = {os.path.join(ad, f) for f in afiles}
        for n, path in sorted(candidates.items()):
            a = cached_load(path)
            for fld, p in cands:
                p = unborder(p, a)
                s = float(np.abs(p - a).mean())
                if path in nominal_paths and (nominal_best is None or s < nominal_best):
                    nominal_best = s
                if best is None or s < best[0]:
                    best = (s, path, a, fld, p)
        _, af_path, a, fld, p = best
        af = os.path.basename(af_path)
        with open(os.path.join(run, "port", label + ".frame")) as f:
            port_frame = int(f.read())
        row.update(analyze(p, a))
        row["port_frame"] = port_frame
        row["ares_frame"] = int(af[2:-4])
        row["ares_offset"] = int(af[2:-4]) - 1 - frame  # ares frame n = route frame n - 1
        if timing_window:
            row["nominal_score"] = round(nominal_best, 2)
            row["timing_window"] = timing_window
            row["timing_adjusted"] = af_path not in nominal_paths
            if row["timing_adjusted"]:
                row["hints"].append("timing aligned %+d frames (nominal score %.1f)" %
                                    (row["ares_offset"], row["nominal_score"]))
        lo, hi = int(afiles[0][2:-4]), int(afiles[-1][2:-4])
        if int(af[2:-4]) in (lo, hi) and row["score"] > 2:
            row["hints"].append("best ares frame at the window's edge: timing?")
        p0, a0 = load(pp, blur=False, field=fld), load(af_path, blur=False)  # (p0 as the port drew it)
        img = np.concatenate([p0.astype(np.uint8), a0.astype(np.uint8), heat(p, a)], axis=1)
        out = os.path.join(cmp_dir, "%s__%s.png" % (name, label))
        Image.fromarray(img).resize((img.shape[1] * 2, img.shape[0] * 2), Image.NEAREST).save(out, optimize=True)
        row["picture"] = os.path.relpath(out, os.path.dirname(cmp_dir))
        rows.append(row)
    return rows


def rescore(rep):
    """The rows of an existing report, with the numbers recomputed from its cmp pictures (port | ares | difference at
    2x, unblurred): for a report whose ares frames were deleted."""
    rows = json.load(open(os.path.join(rep, "report.json")))
    for r in rows:
        if r.get("score") is None or not r.get("picture"):
            continue
        im = Image.open(os.path.join(rep, r["picture"])).convert("RGB")
        im = im.resize((im.size[0] // 2, im.size[1] // 2), Image.NEAREST)
        w = im.size[0] // 3
        pa = []
        for x in (0, w):
            panel = im.crop((x, 0, x + w, im.size[1]))
            if BLUR > 0:
                panel = panel.filter(ImageFilter.GaussianBlur(BLUR))
            pa.append(np.asarray(panel, dtype=np.int16))
        hints_keep = [h for h in r["hints"] if h.startswith(("best ares frame", "timing aligned"))]
        r.update(analyze(unborder(pa[0], pa[1]), pa[1]))
        r["hints"] += hints_keep
    return rows


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    if sys.argv[1] == "--rescore":
        for rep in sys.argv[2:]:
            write_report(os.path.abspath(rep), rescore(os.path.abspath(rep)))
        return
    rep = os.path.abspath(sys.argv[1])
    cmp_dir = os.path.join(rep, "cmp")
    os.makedirs(cmp_dir, exist_ok=True)
    args = sys.argv[2:]
    timing_window = 0
    if "--timing-window" in args:
        i = args.index("--timing-window")
        timing_window = int(args[i + 1])
        if timing_window < 0:
            sys.exit("--timing-window must be nonnegative")
        del args[i:i + 2]
    rows = []
    for run in args:
        rows += compare_run(run, cmp_dir, timing_window)
    write_report(rep, rows)


def write_report(rep, rows):
    ok = sorted((r for r in rows if r.get("score") is not None), key=lambda r: -r["score"])
    missing = [r for r in rows if r.get("score") is None]
    json.dump(ok + missing, open(os.path.join(rep, "report.json"), "w"), indent=1, ensure_ascii=False)
    md = ["# Port vs ares: %d checkpoints\n" % len(rows),
          "Score = mean absolute RGB difference at 320x240 after a slight blur (0 = identical). Pictures: port | ares | difference.\n",
          "Lit = the score with a smooth lighting difference (floor, overall brightness) taken out.\n",
          "| # | checkpoint | score | lit | bad% | frames off | bias R/G/B | detail | hints |",
          "|---|---|---|---|---|---|---|---|---|"]
    if any("timing_window" in r for r in rows):
        md.insert(3, "Timing-aligned report: searches stay within each move/turn. Original-window scores remain in "
                     "`report.json` as `nominal_score`; adjusted matches show their offsets and nominal scores below.\n")
    for i, r in enumerate(ok, 1):
        md.append("| %d | [%s / %s](%s) | %.1f | %.1f | %.1f | %+d | %s | %.2f | %s |" % (
            i, r["run"], r["label"], r["picture"], r["score"], r["lit"], r["bad"], r["ares_offset"],
            "/".join("%+.0f" % b for b in r["bias"]), r["detail"], "; ".join(r["hints"])))
    for r in missing:
        md.append("| - | %s / %s | no %s picture | | | | | | |" % (r["run"], r["label"], r["missing"]))
    open(os.path.join(rep, "report.md"), "w").write("\n".join(md) + "\n")
    print("%d checkpoints compared, %d missing -> %s" % (len(ok), len(missing), os.path.join(rep, "report.md")))
    for r in ok[:10]:
        print("  %6.1f  %s / %s  %s" % (r["score"], r["run"], r["label"], "; ".join(r["hints"])))


if __name__ == "__main__":
    main()
