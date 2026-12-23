#!/usr/bin/env python3
"""Makes a small Japanese UTAU voicebank to test src/port/announcer_utau.cpp with, when no real one is at hand.

Usage: tools/announcer/make_test_voicebank.py <out folder>   (needs: pip install pyopenjtalk numpy scipy)

Each syllable is spoken on one long, level note by Open JTalk with its "Mei" voice (CC BY 3.0, HTS Voice "Mei",
MMDAgent Project Team, Nagoya Institute of Technology), and an oto.ini in Shift-JIS says where its vowel starts, as in the
voicebanks of singers.
"""
import os
import sys

import numpy as np
import pyopenjtalk
from scipy.io import wavfile

KANA = """あ い う え お か き く け こ が ぎ ぐ げ ご さ し す せ そ ざ じ ず ぜ ぞ た ち つ て と だ で ど な に ぬ ね の
は ひ ふ へ ほ ば び ぶ べ ぼ ぱ ぴ ぷ ぺ ぽ ま み む め も や ゆ よ ら り る れ ろ わ ん きゃ きゅ きょ ぎゃ ぎゅ ぎょ しゃ しゅ
しょ じゃ じゅ じょ ちゃ ちゅ ちょ にゃ にゅ にょ ひゃ ひゅ ひょ びゃ びゅ びょ ぴゃ ぴゅ ぴょ みゃ みゅ みょ りゃ りゅ りょ
ふぁ ふぃ ふぇ ふぉ てぃ とぅ でぃ しぇ じぇ ちぇ うぃ うぇ うぉ""".split()


def spectra(x, rate):
    """One smoothed log spectrum every 5 ms"""
    size, hop = rate // 40, rate // 200
    frames = np.lib.stride_tricks.sliding_window_view(x, size)[::hop] * np.hanning(size)
    power = np.abs(np.fft.rfft(frames))[:, : size // 6]
    return np.log(power.reshape(len(power), -1, 5)[:, :, :].mean(2) + 30) if power.shape[1] % 5 == 0 else \
        np.log(power[:, : power.shape[1] // 5 * 5].reshape(len(power), -1, 5).mean(2) + 30)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    lines = []
    for number, kana in enumerate(KANA):
        labels = pyopenjtalk.extract_fullcontext(kana + "ーーー")
        x, rate = pyopenjtalk.synthesize(labels, half_tone=4.0)
        loud = np.flatnonzero(np.abs(x) > 250)
        x = x[loud[0]: loud[-1]]
        s = spectra(x, rate)
        middle = s[len(s) // 3: len(s) // 2]
        steady, spread = middle.mean(0), np.abs(middle - middle.mean(0)).mean()
        far = np.abs(s - steady).mean(1) > max(3 * spread, 0.55)
        head = far[: len(s) // 3]
        vowel = 0 if kana in "あいうえおん" else (np.flatnonzero(head)[-1] * 5 + 10 if head.any() else 40)
        silence = np.zeros(rate // 20)
        wavfile.write(os.path.join(out, f"{number:03d}.wav"), rate, np.concatenate([silence, x, silence]).astype(np.int16))
        lines.append(f"{number:03d}.wav={kana},50,{vowel + 60},{50 + len(x) * 300 // rate},{vowel},{min(30, vowel // 2)}\r\n")
    with open(os.path.join(out, "oto.ini"), "wb") as f:
        f.write("".join(lines).encode("shift_jis"))
    print(len(lines), "syllables")


if __name__ == "__main__":
    main()
