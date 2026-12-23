#!/usr/bin/env python3
"""Draws the names of the Gym Leader Castle's five cups (the Cup format of "Continues in the Gym Leader Castle"):
assets/textures/castle_cups/cup<1-5>_<lang>.png.

The metal plates before a battle and after a cup ("<NAME>" over "CLEAR!") hold pictures, one for each gym in the ROM
(texture archive files 0x5E, 0x60, 0x62, 0x6B). The game has none for a cup of several gyms, so these are drawn from
fonts alone, in the chrome style the VS title of make_mobile_banners.py uses: nothing in them comes from the ROM.
src/port/localized_textures.cpp gives them to the game.

Usage: tools/mobile_banners/make_castle_cup_titles.py <google/fonts checkout> [out dir]

Fonts (all SIL OFL, from https://github.com/google/fonts): ofl/barlowcondensed (Latin), ofl/mplus1p (Japanese),
ofl/blackhansans (Korean). Needs Pillow and numpy.
"""
import pathlib, sys

from PIL import Image

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from make_mobile_banners import vs_title

# Japanese is in kana like the ROM's own titles. Small letters as in the ROM's titles (POKé): ordinals only.
TEXT = {
    "en": ("1ST JOHTO CUP", "2ND JOHTO CUP", "3RD JOHTO CUP", "KANTO CUP", "ELITE 4 CUP"),
    "es": ("1.ª COPA JOHTO", "2.ª COPA JOHTO", "3.ª COPA JOHTO", "COPA KANTO", "COPA ALTO MANDO"),
    "jp": ("だい1ジョウトカップ", "だい2ジョウトカップ", "だい3ジョウトカップ", "カントーカップ", "してんのうカップ"),
    "pt": ("1ª COPA JOHTO", "2ª COPA JOHTO", "3ª COPA JOHTO", "COPA KANTO", "COPA ELITE DOS QUATRO"),
    "de": ("1. JOHTO-CUP", "2. JOHTO-CUP", "3. JOHTO-CUP", "KANTO-CUP", "TOP-VIER-CUP"),
    "ko": ("제1 성도컵", "제2 성도컵", "제3 성도컵", "관동컵", "사천왕컵"),
    "fr": ("1re COUPE JOHTO", "2e COUPE JOHTO", "3e COUPE JOHTO", "COUPE KANTO", "COUPE CONSEIL 4"),
    "it": ("1ª COPPA JOHTO", "2ª COPPA JOHTO", "3ª COPPA JOHTO", "COPPA KANTO", "COPPA SUPERQUATTRO"),
}
MAX_WIDTH = 352  # the ROM's widest (BLACKTHORN GYM BATTLE)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    fonts = pathlib.Path(sys.argv[1]) / "ofl"
    out = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else \
        pathlib.Path(__file__).resolve().parents[2] / "assets/textures/castle_cups"
    out.mkdir(parents=True, exist_ok=True)
    latin = dict(font=str(fonts / "barlowcondensed/BarlowCondensed-ExtraBold.ttf"), condense=0.96)
    styles = {
        "jp": dict(font=str(fonts / "mplus1p/MPLUS1p-Black.ttf"), condense=0.88, shear=0.35),
        "ko": dict(font=str(fonts / "blackhansans/BlackHanSans-Regular.ttf")),
    }
    for lang, names in TEXT.items():
        for cup, name in enumerate(names, 1):
            image = Image.fromarray(vs_title(name, size=(MAX_WIDTH, 37), **styles.get(lang, latin)))
            # cut to the ink: the game centres a picture by its width, which the N64 texture needs in eights
            left, _, right, _ = image.getchannel("A").getbbox()
            width = (right - left + 2 + 7) // 8 * 8
            left -= (width - (right - left)) // 2
            image.crop((left, 0, left + width, 37)).save(out / f"cup{cup}_{lang}.png")
    print("wrote", out)


if __name__ == "__main__":
    main()
