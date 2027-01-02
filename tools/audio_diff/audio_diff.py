#!/usr/bin/env python3 -I
"""Compares the port's game sound with ares, scene by scene (numpy + Pillow).

  tools/audio_diff/audio_diff.py <run dir> [--scene LABEL:FROM:TO ...] [--search S] [--wav]

<run dir> is a tools/screen_diff/run.py output directory recorded with sound on both sides
(tools/audio_diff/record.sh does that): port.pcm (PORT_AUDIO_DUMP: s16 stereo at the AI rate, host byte order, plus
port.pcm.frames = "<VI frame> <samples>" per buffer, and the rate in port.log's "[audio] rate" line) and ares.pcm
(ARES_REF_WAV: s16le stereo 48 kHz, plus ares.pcm.frames = u32 samples written after each VI frame).

Scenes: by default one per route checkpoint, from that checkpoint to the next one (the last runs to the end), placed
on each side by the frame the side actually reached it (port/<label>.frame for the port; the route frame + 1 for
ares). --scene LABEL:FROM:TO adds a scene given in ares VI frames (the port side then starts at the same frame, shifted
by the nearest checkpoint's port/ares offset). The port usually reaches a scene a little earlier or later than ares
(loads), so each scene is aligned on its own: the port's loudness envelope is slid against ares' by up to --search
seconds (default 3) and the best match kept; that offset is reported (timing, not sound).

Per scene: level (dBFS RMS) of both and the difference, envelope correlation (10 ms loudness, after alignment),
spectrum correlation (long-term, 48 log bands 50 Hz-16 kHz, in dB), spectrogram correlation (the same bands every
20 ms), chroma correlation (12 pitch classes, the notes being played), onsets per second (spectral flux peaks), spectral
flatness (~0.7+ is noise, ~0.1-0.3 music or voice) and a verdict:
  match        everything above lines up (envelope >= 0.8, spectrogram >= 0.8, level within 3 dB)
  silent       both sides silent (both below -60 dBFS)
  port silent  ares plays something, the port nothing
  port only    the port plays something, ares nothing
  noise        the port's flatness is far above ares' (garbage samples: wrong byte order, bad ADPCM state)
  level        same sound, level off by more than 3 dB
  timbre       same timing, different spectrum (wrong instrument/sample, filter, reverb)
  timing       the spectrum matches but the loudness over time does not (notes late, early, missing, tempo)
  differs      nothing lines up
and a picture <out>/<label>.png: the port's spectrogram | ares' | the difference (red: louder on the port, blue:
louder on ares), with both loudness curves under them; the score in the picture is the spectrogram correlation.
Results go to <run dir>/audio/report.md and scenes.tsv. --wav also writes each scene of both sides as .wav files
(aligned, the port resampled to 48 kHz) for listening. Nothing here goes into the repository: the recordings are the
game's own sound.
"""
import math, os, struct, sys, wave

import numpy as np

ARES_RATE = 48000
VI_RATE = 48681812.0 / (3094.0 * 263.0)
HOP_S = 0.010        # envelope step
SPEC_HOP_S = 0.020   # spectrogram step
NBANDS = 48
FMIN, FMAX = 50.0, 16000.0
SILENT_DB = -60.0


# ---- loading -----------------------------------------------------------------------------------------------------

def load_pcm(path):
    a = np.fromfile(path, dtype="<i2")
    if len(a) % 2:
        a = a[:-1]
    return a.reshape(-1, 2).astype(np.float32) / 32768.0


def port_rate(run):
    log = os.path.join(run, "port.log")
    rate = None
    if os.path.exists(log):
        for l in open(log, errors="replace"):
            if l.startswith("[audio] rate "):
                rate = int(l.split()[2])
    return rate or 32000


def port_frame_map(run):
    """-> (frames, sample_start): the first sample of the buffer the port queued at each VI frame."""
    path = os.path.join(run, "port.pcm.frames")
    fr, start, pos = [], [], 0
    if os.path.exists(path):
        for l in open(path):
            p = l.split()
            if len(p) >= 2:
                fr.append(int(p[0]))
                start.append(pos)
                pos += int(p[1])
    return np.array(fr, dtype=np.float64), np.array(start, dtype=np.float64)


def ares_frame_map(run):
    path = os.path.join(run, "ares.pcm.frames")
    if not os.path.exists(path):
        return None
    n = np.fromfile(path, dtype="<u4").astype(np.float64)
    return np.arange(1, len(n) + 1, dtype=np.float64), n  # samples written after frame i (frame 1 first)


def frame_to_sample(fmap, frame, rate):
    fr, smp = fmap if fmap is not None else (np.array([]), np.array([]))
    if len(fr) < 2:
        return int(frame / VI_RATE * rate)
    return int(np.interp(frame, fr, smp, left=smp[0] - (fr[0] - frame) * rate / VI_RATE,
                         right=smp[-1] + (frame - fr[-1]) * rate / VI_RATE))


def checkpoints(run):
    """-> [(label, ares_frame, port_frame or None)] from route.txt and port/<label>.frame"""
    out = []
    path = os.path.join(run, "route.txt")
    if not os.path.exists(path):
        return out
    for l in open(path):
        p = l.split()
        if p and p[0] == "shot":
            f, label = int(p[1]), p[2]
            pf = os.path.join(run, "port", label + ".frame")
            out.append((label, f + 1, int(open(pf).read()) if os.path.exists(pf) else None))
    return out


# ---- analysis ----------------------------------------------------------------------------------------------------

def mono(x):
    return x.mean(axis=1) if x.ndim == 2 else x


def envelope(x, rate):
    hop = max(1, int(rate * HOP_S))
    n = len(x) // hop
    if n == 0:
        return np.zeros(0)
    b = x[: n * hop].reshape(n, hop)
    return np.sqrt((b * b).mean(axis=1) + 1e-12)


def db(v):
    return 20 * np.log10(np.maximum(v, 1e-6))


def band_matrix(rate, nfft):
    freqs = np.fft.rfftfreq(nfft, 1.0 / rate)
    edges = np.geomspace(FMIN, min(FMAX, rate / 2 * 0.98), NBANDS + 1)
    m = np.zeros((NBANDS, len(freqs)), dtype=np.float32)
    for i in range(NBANDS):
        sel = (freqs >= edges[i]) & (freqs < edges[i + 1])
        if not sel.any():  # narrow low bands: nearest bin
            sel = np.zeros_like(freqs, dtype=bool)
            sel[np.argmin(abs(freqs - math.sqrt(edges[i] * edges[i + 1])))] = True
        m[i, sel] = 1.0 / sel.sum()
    return m, freqs


def stft_power(x, rate):
    hop = int(rate * SPEC_HOP_S)
    nfft = 1 << int(math.ceil(math.log2(rate * 0.064)))
    if len(x) < nfft:
        x = np.pad(x, (0, nfft - len(x)))
    n = 1 + (len(x) - nfft) // hop
    idx = np.arange(nfft)[None, :] + hop * np.arange(n)[:, None]
    frames = x[idx] * np.hanning(nfft)[None, :].astype(np.float32)
    p = np.abs(np.fft.rfft(frames, axis=1)) ** 2
    return p, nfft


def analyze(x, rate):
    """x mono float -> dict of features"""
    p, nfft = stft_power(x, rate)
    m, freqs = band_matrix(rate, nfft)
    bands = p @ m.T  # frames x NBANDS
    # chroma: power per pitch class, 65 Hz - 4 kHz
    sel = (freqs >= 65) & (freqs <= 4000)
    pc = np.round(12 * np.log2(freqs[sel] / 440.0)).astype(int) % 12
    chroma = np.zeros((p.shape[0], 12), dtype=np.float32)
    for k in range(12):
        chroma[:, k] = p[:, sel][:, pc == k].sum(axis=1)
    # flatness over 100 Hz - 10 kHz, on frames that are not silent
    fsel = (freqs >= 100) & (freqs <= 10000)
    pp = p[:, fsel] + 1e-12
    flat = np.exp(np.log(pp).mean(axis=1)) / pp.mean(axis=1)
    loud = pp.mean(axis=1)
    keep = loud > loud.max() * 1e-4 if len(loud) else loud > 0
    # onsets: half-wave rectified log band flux, peaks above an adaptive threshold
    lb = np.log10(bands + 1e-10)
    flux = np.maximum(np.diff(lb, axis=0), 0).sum(axis=1) if len(lb) > 1 else np.zeros(0)
    onsets = 0
    if len(flux) > 3:
        thr = np.median(flux) + 2.5 * flux.std()
        pk = (flux[1:-1] > flux[:-2]) & (flux[1:-1] >= flux[2:]) & (flux[1:-1] > thr) & (flux[1:-1] > 1.0)
        onsets = int(pk.sum())
    return dict(bands=bands, chroma=chroma, flat=float(np.median(flat[keep])) if keep.any() else 0.0,
                onsets=onsets, rms=float(np.sqrt((x * x).mean() + 1e-12)), env=envelope(x, rate),
                dur=len(x) / rate)


def corr(a, b):
    a = np.asarray(a, dtype=np.float64).ravel()
    b = np.asarray(b, dtype=np.float64).ravel()
    n = min(len(a), len(b))
    if n < 2:
        return float("nan")
    a, b = a[:n] - a[:n].mean(), b[:n] - b[:n].mean()
    d = math.sqrt((a * a).sum() * (b * b).sum())
    return float((a * b).sum() / d) if d > 0 else float("nan")


def best_lag(env_p, env_a, max_lag):
    """lag (in envelope steps) to add to the port's start so its loudness lines up with ares'"""
    lp, la = db(env_p), db(env_a)
    best, best_c = 0, -2.0
    n = min(len(lp), len(la))
    for lag in range(-max_lag, max_lag + 1):
        if lag >= 0:
            a, b = lp[lag:lag + n], la[:n]
        else:
            a, b = lp[:n + lag], la[-lag:n]
        m = min(len(a), len(b))
        if m < max(10, n // 3):
            continue
        a, b = a[:m], b[:m]
        if a.std() < 1e-3 or b.std() < 1e-3:
            continue
        c = corr(a, b)
        if c > best_c:
            best, best_c = lag, c
    return best, best_c


def verdict(r):
    pa, aa = r["port_db"], r["ares_db"]
    if pa < SILENT_DB and aa < SILENT_DB:
        return "silent"
    if pa < SILENT_DB:
        return "port silent"
    if aa < SILENT_DB:
        return "port only"
    if r["port_flat"] > max(0.45, r["ares_flat"] * 2.5):
        return "noise"
    env, spg, spec = r["env_corr"], r["spec_t_corr"], r["spec_corr"]
    lvl = abs(pa - aa)
    if env >= 0.8 and spg >= 0.8 and lvl <= 3:
        return "match"
    if env >= 0.8 and spg >= 0.8:
        return "level"
    if env >= 0.6 and spec < 0.85:
        return "timbre"
    if spec >= 0.85:
        return "timing"
    return "differs"


# ---- pictures ----------------------------------------------------------------------------------------------------

def spec_image(bands, lo=-90.0, hi=-10.0):
    d = 10 * np.log10(bands.T[::-1] + 1e-12)  # bands x time, high bands on top
    return np.clip((d - lo) / (hi - lo), 0, 1), d


def picture(path, label, pa, aa, r):
    from PIL import Image, ImageDraw
    n = min(pa["bands"].shape[0], aa["bands"].shape[0])
    if n == 0:
        return
    ip, dp = spec_image(pa["bands"][:n])
    ia, da = spec_image(aa["bands"][:n])
    diff = np.clip((dp - da) / 30.0, -1, 1)
    sx = max(1, min(6, 900 // n))
    sy = 4
    h = NBANDS * sy

    def heat(v):
        v = v[..., None]
        rgb = np.concatenate([np.clip(v * 3, 0, 1), np.clip(v * 3 - 1, 0, 1), np.clip(v * 3 - 2, 0, 1) * 0.7 + v * 0.3],
                             axis=-1)
        return (rgb * 255).astype(np.uint8)

    def signed(v):
        v = v[..., None]
        rgb = np.concatenate([np.clip(v, 0, 1), np.zeros_like(v), np.clip(-v, 0, 1)], axis=-1) + 0.0
        rgb += (1 - np.abs(v)) * 0.08
        return (np.clip(rgb, 0, 1) * 255).astype(np.uint8)

    tiles = [heat(ip), heat(ia), signed(diff)]
    tiles = [Image.fromarray(t).resize((n * sx, h), Image.NEAREST) for t in tiles]
    w = n * sx
    env_h = 70
    img = Image.new("RGB", (w * 3 + 40, h + env_h + 50), (16, 16, 16))
    dr = ImageDraw.Draw(img)
    for i, (t, name) in enumerate(zip(tiles, ("port", "ares", "difference (red: louder on port)"))):
        x0 = 10 + i * (w + 10)
        img.paste(t, (x0, 30))
        dr.text((x0, 8), name, fill=(230, 230, 230))
    # loudness curves (dB, -80..0) of both, over the full width
    ep, ea = db(pa["env"]), db(aa["env"])
    m = min(len(ep), len(ea))
    if m > 1:
        W = w * 3 + 20
        y0 = 30 + h + 10
        xs = np.linspace(10, 10 + W, m)
        for e, col in ((ea[:m], (90, 160, 255)), (ep[:m], (255, 120, 90))):
            ys = y0 + env_h - np.clip((e + 80) / 80, 0, 1) * env_h
            dr.line(list(zip(xs.tolist(), ys.tolist())), fill=col, width=1)
        dr.text((10, y0 + env_h - 12), "loudness: port red, ares blue", fill=(200, 200, 200))
    dr.text((10 + 2 * (w + 10), h + env_h + 34),
            "%s  %s  spectrogram corr %.2f" % (label, r["verdict"], r["spec_t_corr"]), fill=(255, 255, 140))
    img.save(path)


def write_wav(path, x, rate):
    x = np.clip(x * 32767, -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(2 if x.ndim == 2 else 1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(x.tobytes())


# ---- driver ------------------------------------------------------------------------------------------------------

def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    run = os.path.abspath(args[0])
    search = 3.0
    extra = []
    want_wav = "--wav" in args
    for i, a in enumerate(args):
        if a == "--search":
            search = float(args[i + 1])
        elif a == "--scene":
            lab, f0, f1 = args[i + 1].split(":")
            extra.append((lab, int(f0), int(f1)))
    out = os.path.join(run, "audio")
    os.makedirs(out, exist_ok=True)
    prate = port_rate(run)
    port = load_pcm(os.path.join(run, "port.pcm")) if os.path.exists(os.path.join(run, "port.pcm")) else np.zeros((0, 2), np.float32)
    ares = load_pcm(os.path.join(run, "ares.pcm"))
    pmap, amap = port_frame_map(run), ares_frame_map(run)
    pm, am = mono(port), mono(ares)

    cps = checkpoints(run)
    scenes = []  # (label, ares f0, ares f1, port f0, port f1)
    for i, (lab, af, pf) in enumerate(cps):
        af1 = cps[i + 1][1] if i + 1 < len(cps) else (len(amap[0]) if amap else int(len(am) / ARES_RATE * VI_RATE))
        pf0 = pf if pf is not None else af
        pf1 = (cps[i + 1][2] if i + 1 < len(cps) and cps[i + 1][2] is not None else pf0 + (af1 - af))
        scenes.append((lab, af, af1, pf0, pf1))
    for lab, f0, f1 in extra:
        near = min(cps, key=lambda c: abs(c[1] - f0)) if cps else None
        off = (near[2] - near[1]) if near and near[2] is not None else 0
        scenes.append((lab, f0, f1, f0 + off, f1 + off))
    if not scenes:
        n = int(len(am) / ARES_RATE * VI_RATE)
        scenes.append(("all", 1, n, 1, n))

    rows = []
    for lab, af0, af1, pf0, pf1 in scenes:
        a0, a1 = frame_to_sample(amap, af0, ARES_RATE), frame_to_sample(amap, af1, ARES_RATE)
        p0, p1 = frame_to_sample(pmap if len(pmap[0]) else None, pf0, prate), frame_to_sample(pmap if len(pmap[0]) else None, pf1, prate)
        a0, a1 = max(0, a0), min(len(am), a1)
        p0 = max(0, p0)
        if a1 - a0 < ARES_RATE * 0.2:
            continue
        # align: slide the port's window (extended by the search range) against ares'
        pad = int(search * prate)
        pseg_wide = pm[max(0, p0 - pad): min(len(pm), p1 + pad)]
        aseg = am[a0:a1]
        env_a = envelope(aseg, ARES_RATE)
        env_pw = envelope(pseg_wide, prate)
        lead = (p0 - max(0, p0 - pad)) // max(1, int(prate * HOP_S))
        best, best_c = 0, -2.0
        if len(env_pw) and len(env_a):
            lp, la = db(env_pw), db(env_a)
            for lag in range(-lead, len(lp) - lead):
                s = lead + lag
                seg = lp[s:s + len(la)]
                if len(seg) < max(10, int(len(la) * 0.6)):
                    break
                if seg.std() < 1e-3 or la[:len(seg)].std() < 1e-3:
                    continue
                c = corr(seg, la[:len(seg)])
                if c > best_c:
                    best, best_c = lag, c
        ps = p0 + best * int(prate * HOP_S)
        pseg = pm[max(0, ps): max(0, ps) + int((a1 - a0) * prate / ARES_RATE)]
        if len(pseg) == 0:
            pseg = np.zeros(int((a1 - a0) * prate / ARES_RATE), np.float32)
        fp, fa = analyze(pseg, prate), analyze(aseg, ARES_RATE)
        n = min(fp["bands"].shape[0], fa["bands"].shape[0])
        lt_p, lt_a = 10 * np.log10(fp["bands"].mean(axis=0) + 1e-12), 10 * np.log10(fa["bands"].mean(axis=0) + 1e-12)
        r = dict(label=lab, ares_from=af0, ares_to=af1, offset_ms=(ps - p0) * 1000.0 / prate,
                 port_db=float(db(fp["rms"])), ares_db=float(db(fa["rms"])),
                 env_corr=corr(db(fp["env"]), db(fa["env"])),
                 spec_corr=corr(lt_p, lt_a),
                 spec_t_corr=corr(10 * np.log10(fp["bands"][:n] + 1e-10), 10 * np.log10(fa["bands"][:n] + 1e-10)),
                 chroma_corr=corr(fp["chroma"][:n].sum(axis=0), fa["chroma"][:n].sum(axis=0)),
                 port_onsets=fp["onsets"] / max(fp["dur"], 1e-3), ares_onsets=fa["onsets"] / max(fa["dur"], 1e-3),
                 port_flat=fp["flat"], ares_flat=fa["flat"], seconds=fa["dur"])
        for k in ("env_corr", "spec_corr", "spec_t_corr", "chroma_corr"):
            if math.isnan(r[k]):
                r[k] = 0.0
        r["verdict"] = verdict(r)
        rows.append(r)
        picture(os.path.join(out, lab + ".png"), lab, fp, fa, r)
        if want_wav:
            seg_p = port[max(0, ps): max(0, ps) + len(pseg)]
            t_a = np.arange(a1 - a0) / ARES_RATE
            t_p = np.arange(len(seg_p)) / prate
            res = np.stack([np.interp(t_a, t_p, seg_p[:, c], right=0) for c in (0, 1)], axis=1) if len(seg_p) else np.zeros((a1 - a0, 2))
            write_wav(os.path.join(out, lab + "_port.wav"), res, ARES_RATE)
            write_wav(os.path.join(out, lab + "_ares.wav"), ares[a0:a1], ARES_RATE)

    cols = ["label", "verdict", "seconds", "offset_ms", "port_db", "ares_db", "env_corr", "spec_corr", "spec_t_corr",
            "chroma_corr", "port_onsets", "ares_onsets", "port_flat", "ares_flat"]
    with open(os.path.join(out, "scenes.tsv"), "w") as f:
        f.write("\t".join(cols) + "\n")
        for r in rows:
            f.write("\t".join(("%.3f" % r[c]) if isinstance(r[c], float) else str(r[c]) for c in cols) + "\n")
    with open(os.path.join(out, "report.md"), "w") as f:
        f.write("# Sound: port vs ares\n\nRun `%s`, port rate %d Hz. Offset = how much later (ms) the port's matching "
                "sound starts than the frame it reached the scene.\n\n" % (os.path.basename(run), prate))
        f.write("| scene | verdict | s | offset ms | port dB | ares dB | envelope | spectrum | spectrogram | chroma "
                "| onsets/s port | ares | flatness port | ares |\n|" + "---|" * 14 + "\n")
        for r in rows:
            f.write("| %s | %s | %.1f | %+.0f | %.1f | %.1f | %.2f | %.2f | %.2f | %.2f | %.1f | %.1f | %.2f | %.2f |\n"
                    % (r["label"], r["verdict"], r["seconds"], r["offset_ms"], r["port_db"], r["ares_db"],
                       r["env_corr"], r["spec_corr"], r["spec_t_corr"], r["chroma_corr"], r["port_onsets"],
                       r["ares_onsets"], r["port_flat"], r["ares_flat"]))
        f.write("\nPictures: `<scene>.png` (port | ares | difference spectrograms, loudness curves below).\n")
    for r in rows:
        print("%-28s %-12s port %6.1f dB ares %6.1f dB  env %.2f  spec %.2f  spg %.2f  chroma %.2f  offset %+.0f ms"
              % (r["label"], r["verdict"], r["port_db"], r["ares_db"], r["env_corr"], r["spec_corr"], r["spec_t_corr"],
                 r["chroma_corr"], r["offset_ms"]))
    print("report:", os.path.join(out, "report.md"))


if __name__ == "__main__":
    main()
