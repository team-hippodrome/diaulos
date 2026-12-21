#!/usr/bin/env python3 -I
"""Draws the How to play placeholders: assets/textures/mobile_stadium/howto_missing_<w>x<h>_<lang>.png.

Mobile Stadium's How to play shows four photos (ROM table entry 13, files 55-58) that the US and European ROMs ship
as blank black pictures; only the Japanese ROM has them. With a Japanese ROM beside the US one the port shows its
photos (src/port/language_rom.cpp LoadHowToPlayPictures); without one, src/port/localized_textures.cpp draws these in
their place: a note, in the text language, saying where the picture can come from.

Usage: tools/mobile_banners/make_howto_placeholders.py <google/fonts checkout> [out dir]

Fonts (SIL OFL, from https://github.com/google/fonts, a sparse checkout of these folders is enough):
ofl/mplusrounded1c (Latin, kana and kanji), ofl/nanumgothic (Hangul). Needs Pillow and fontTools.
"""
import pathlib, sys

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

TITLE = "ポケモンスタジアム金銀"
# {title} is drawn in yellow. es is Castilian (text the port adds to the Spanish ROM's).
TEXT = {
    "en": "Please put a Japanese {title} ROM next to your US ROM to be able to view this picture. It was excluded from the US ROM.",
    "es": "Pon una ROM japonesa de {title} junto a tu ROM estadounidense para poder ver esta imagen. Se excluyó de la ROM estadounidense.",
    "pt": "Coloque uma ROM japonesa de {title} ao lado da sua ROM americana para poder ver esta imagem. Ela foi excluída da ROM americana.",
    "de": "Lege ein japanisches ROM von {title} neben dein US-ROM, um dieses Bild sehen zu können. Es wurde aus dem US-ROM entfernt.",
    "fr": "Placez une ROM japonaise de {title} à côté de votre ROM américaine pour voir cette image. Elle a été retirée de la ROM américaine.",
    "it": "Metti una ROM giapponese di {title} accanto alla tua ROM americana per poter vedere questa immagine. È stata esclusa dalla ROM americana.",
    "ko": "이 그림을 보려면 일본판 {title} ROM을 미국판 ROM 옆에 넣어 주세요. 미국판 ROM에서는 빠졌습니다.",
    "jp": "この画像を見るには、日本版「{title}」のROMを北米版ROMと同じフォルダに置いてください。北米版ROMには入っていません。",
}
SIZES = [(144, 96), (144, 112)]  # file 55; files 56-58
SS = 4  # supersampling
MARGIN = 6
WHITE, YELLOW = (255, 255, 255), (255, 205, 0)


class Fonts:
    """M PLUS Rounded 1c, with Nanum Gothic for what it lacks (Hangul)."""

    def __init__(self, gf):
        self.paths = [gf / "ofl/mplusrounded1c/MPLUSRounded1c-Bold.ttf", gf / "ofl/nanumgothic/NanumGothic-Bold.ttf"]
        self.cmaps = [TTFont(p).getBestCmap() for p in self.paths]
        self.cache = {}

    def get(self, ch, size):
        i = next((k for k, c in enumerate(self.cmaps) if ord(ch) in c), 0)
        key = (i, size)
        if key not in self.cache:
            self.cache[key] = ImageFont.truetype(str(self.paths[i]), size)
        return self.cache[key]

    def width(self, s, size):
        return sum(self.get(ch, size).getlength(ch) for ch in s)


NO_LINE_START = "、。」』）・ーっゃゅょァィゥェォッャュョ"
NO_LINE_END = "「『（"


def units(text, cjk):
    """The pieces a line may break between, each a list of (character, colour): words for spaced scripts (a word
    holding the title keeps it whole, as in German "...金銀-ROM"), characters for Japanese, with the title whole and
    no line starting with a closing mark or small kana or ending with an opening one."""
    chars = []
    before, after = text.split("{title}")
    chars += [(ch, WHITE) for ch in before]
    title_at = len(chars)
    chars += [(ch, YELLOW) for ch in TITLE]
    chars += [(ch, WHITE) for ch in after]
    out = []
    if not cjk:
        word = []
        for ch, colour in chars:
            word.append((ch, colour))
            if ch == " ":
                out.append(word)
                word = []
        if word:
            out.append(word)
        return out
    k = 0
    while k < len(chars):
        if k == title_at:
            out.append(chars[k:k + len(TITLE)])
            k += len(TITLE)
        else:
            out.append([chars[k]])
            k += 1
    merged = []
    for u in out:
        if merged and (u[0][0] in NO_LINE_START or merged[-1][-1][0] in NO_LINE_END):
            merged[-1] = merged[-1] + u
        else:
            merged.append(u)
    return merged


def text_of(pieces):
    return "".join(ch for ch, _ in pieces)


def layout(text, lang, fonts, size, width):
    lines, line = [], []
    for u in units(text, lang == "jp"):
        if line and fonts.width(text_of(line + u).rstrip(" "), size) > width:
            lines.append(line)
            line = []
        line = line + u
    if line:
        lines.append(line)
    return lines


def draw(text, lang, fonts, w, h):
    inner_w, inner_h = (w - 2 * MARGIN) * SS, (h - 2 * MARGIN) * SS
    for px in range(13, 6, -1):  # the largest letters that fit
        size = px * SS
        step = round(size * 1.25)
        lines = layout(text, lang, fonts, size, inner_w)
        if len(lines) * step <= inner_h + (step - size) and all(
                fonts.width(text_of(ln).rstrip(" "), size) <= inner_w for ln in lines):
            break
    im = Image.new("RGB", (w * SS, h * SS), (0, 0, 0))
    d = ImageDraw.Draw(im)
    top = MARGIN * SS + (inner_h - (len(lines) * step - (step - size))) // 2
    for n, ln in enumerate(lines):
        lw = fonts.width(text_of(ln).rstrip(" "), size)
        x = MARGIN * SS + (inner_w - lw) / 2
        y = top + n * step + size  # baseline
        for ch, colour in ln:
            f = fonts.get(ch, size)
            d.text((x, y), ch, font=f, fill=colour, anchor="ls")
            x += f.getlength(ch)
    return im.resize((w, h), Image.LANCZOS)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    fonts = Fonts(pathlib.Path(sys.argv[1]))
    out = pathlib.Path(sys.argv[2] if len(sys.argv) > 2 else
                       pathlib.Path(__file__).resolve().parents[2] / "assets/textures/mobile_stadium")
    out.mkdir(parents=True, exist_ok=True)
    for lang, text in TEXT.items():
        for w, h in SIZES:
            draw(text, lang, fonts, w, h).save(out / f"howto_missing_{w}x{h}_{lang}.png")


if __name__ == "__main__":
    main()
