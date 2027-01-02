#!/usr/bin/env python3 -I
"""Draws the translated Mobile Stadium banners: assets/textures/mobile_stadium/<banner>_<lang>.png.

The Japanese-only Mobile Stadium kept its katakana pictures in every release of the game (US and Europe): the welcome
sign beside the mode's menu (texture archive file 0xFD), the plate over the Battle Data screens (0xFE) and the title of
the VS screen before a battle (0x63). These are those pictures with the katakana written in each language the port
offers (the Japanese text keeps the originals, English included). src/port/localized_textures.cpp puts them in place
of the ROM's when the game loads them.

Usage: tools/mobile_banners/make_mobile_banners.py <Pokemon Stadium 2 (USA) .z64> <google/fonts checkout> [out dir]

The yellow plates are rebuilt from the ROM's (their bevel; the text area is the plate's flat yellow), so no picture
from the ROM is kept whole. The welcome sign's Pikachu is left out on purpose: the port copies it from the ROM's
picture at run time (localized_textures.cpp kWelcomePikachu), so the area right of the first big line stays empty.
The VS title is drawn from scratch in the chrome style of the game's English VS titles (EDIT RULE, ANYTHING GOES).

Fonts (all SIL OFL, from https://github.com/google/fonts, a sparse checkout of these folders is enough):
ofl/mplusrounded1c (Latin text on the yellow plates), ofl/barlowcondensed (Latin VS title), ofl/jua (Korean text on
the plates), ofl/blackhansans (Korean VS title). Needs Pillow and numpy.
"""
import pathlib, struct, sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

# The text of each banner. The welcome sign: a small line, the mode's name in two big lines (the first one beside
# Pikachu) and two small lines under them; English is the ROM's own English, reworded.
TEXT = {
    "en": dict(welcome="Welcome to", line1="Mobile", line2="Stadium",
               small1="The ultimate Pokémon battle is about to begin!", small2="Step into the Mobile Stadium.",
               header="Mobile Stadium", vs="MOBILE STADIUM"),
    "es": dict(welcome="Bienvenido al", line1="Estadio", line2="Móvil",
               small1="¡La batalla Pokémon definitiva va a comenzar!", small2="Pasa al Estadio Móvil.",
               header="Estadio Móvil", vs="ESTADIO MóVIL"),
    "pt": dict(welcome="Bem-vindo ao", line1="Estádio", line2="Móvel",
               small1="A batalha Pokémon definitiva vai começar!", small2="Entre no Estádio Móvel.",
               header="Estádio Móvel", vs="ESTáDIO MóVEL"),
    "de": dict(welcome="Willkommen im", line1="Mobilen", line2="Stadion",
               small1="Der ultimative Pokémon-Kampf beginnt gleich!", small2="Tritt ein ins Mobile Stadion.",
               header="Mobiles Stadion", vs="MOBILES STADION"),
    "fr": dict(welcome="Bienvenue au", line1="Stade", line2="Mobile",
               small1="L'ultime combat Pokémon va commencer !", small2="Entrez dans le Stade Mobile.",
               header="Stade Mobile", vs="STADE MOBILE"),
    "it": dict(welcome="Benvenuti allo", line1="Stadio", line2="Mobile",
               small1="La sfida Pokémon definitiva sta per iniziare!", small2="Entra nello Stadio Mobile.",
               header="Stadio Mobile", vs="STADIO MOBILE"),
    "ko": dict(welcome="어서 오세요!", line1="모바일", line2="스타디움",
               small1="최고의 포켓몬 배틀이 곧 시작됩니다!", small2="모바일 스타디움으로 들어오세요.",
               header="모바일 스타디움", vs="모바일 스타디움"),
}
# (A Unicode capital with an accent has no room above the VS title's letters: the European ROMs' own VS titles use the
# small accented letter, CAMPEóN, AZAFRáN, so these do too.)

SS = 4  # supersampling
YELLOW = (255, 205, 0)
ROM_TABLE = 0x437620  # the US ROM's 19-word archive table (36220.c); word 1 = the texture archive


def yay0(src):
    size, links, chunks = struct.unpack(">III", src[4:16])
    out = bytearray()
    mask_pos, bits, left = 16, 0, 0
    while len(out) < size:
        if left == 0:
            bits = struct.unpack(">I", src[mask_pos:mask_pos + 4])[0]
            mask_pos += 4
            left = 32
        if bits & 0x80000000:
            out.append(src[chunks])
            chunks += 1
        else:
            v = struct.unpack(">H", src[links:links + 2])[0]
            links += 2
            dist, n = (v & 0xFFF) + 1, v >> 12
            if n == 0:
                n = src[chunks] + 18
                chunks += 1
            else:
                n += 2
            for _ in range(n):
                out.append(out[-dist])
        bits = (bits << 1) & 0xFFFFFFFF
        left -= 1
    return bytes(out)


def rom_texture(rom, file, entry):
    """Texture `entry` of texture archive file `file` as RGBA (RGBA16 only, which the plates are)."""
    base = struct.unpack(">I", rom[ROM_TABLE + 4:ROM_TABLE + 8])[0]
    off, size = struct.unpack(">II", rom[base + 16 + file * 16:base + 24 + file * 16])
    data = rom[base + off:base + off + size]
    if data[:8] == b"PERS-SZP":
        data = yay0(data[struct.unpack(">I", data[8:12])[0]:])
    head = (struct.unpack(">I", data[4 + 4 * entry:8 + 4 * entry])[0] & 0xFFFFF) - 8
    w, h, fmt, siz = struct.unpack(">HHBB", data[head:head + 6])
    assert (fmt, siz) == (0, 2), "not RGBA16"
    px = np.frombuffer(data, ">u2", w * h, head + 8).reshape(h, w // 4, 2, 2).copy()
    px[1::2] = px[1::2, :, ::-1]  # odd rows have their 4-byte words swapped (TMEM layout)
    px = px.reshape(h, w).astype(np.uint32)
    rgba = np.stack([(px >> 11) & 31, (px >> 6) & 31, (px >> 1) & 31], -1) * 255 // 31
    return np.concatenate([rgba, (px & 1)[..., None] * 255], -1).astype(np.uint8)


def plate(orig, top, bottom, left, right):
    """The yellow plate with its bevel and nothing on it: each bevel band is the median of the original's (the text
    crosses only a few of its rows or columns), the corners are the original's, the rest flat yellow."""
    h, w, _ = orig.shape
    p = np.zeros_like(orig)
    p[...] = YELLOW + (255,)
    if top:
        p[:top] = np.median(orig[:top], axis=1, keepdims=True).astype(np.uint8)
    if bottom:
        p[h - bottom:] = np.median(orig[h - bottom:], axis=1, keepdims=True).astype(np.uint8)
    if left:
        p[:, :left] = np.median(orig[:, :left], axis=0, keepdims=True).astype(np.uint8)
    if right:
        p[:, w - right:] = np.median(orig[:, w - right:], axis=0, keepdims=True).astype(np.uint8)
    for ys, xs in ((slice(0, top), slice(0, left)), (slice(h - bottom, h), slice(0, left)),
                   (slice(0, top), slice(w - right, w)), (slice(h - bottom, h), slice(w - right, w))):
        if ys.stop > ys.start and xs.stop > xs.start:
            p[ys, xs] = orig[ys, xs]
    return p


def line_image(text, font, cap, max_width, shear=0.0, condense=1.0):
    """One line of text at SS times the size, its baseline at row 2 * cap and its ink starting at column 2 * SS:
    `cap` pixels from the baseline to the top of a capital (H; Hangul uses the em box), narrowed to max_width."""
    probe = ImageFont.truetype(font, 100)
    ref = probe.getbbox("H" if probe.getbbox("H")[2] > 0 else "가", anchor="ls")
    f = ImageFont.truetype(font, max(1, round(100 * cap * SS / -ref[1])))
    box = f.getbbox(text, anchor="ls")
    base = 2 * cap * SS
    im = Image.new("L", (box[2] - box[0] + 4 * SS, 3 * cap * SS), 0)
    ImageDraw.Draw(im).text((2 * SS - box[0], base), text, font=f, fill=255, anchor="ls")
    width = (box[2] - box[0]) * condense + shear * cap * SS
    scale = condense * min(1.0, max_width * SS / width) if max_width else condense
    if scale != 1.0:
        im = im.resize((max(1, round(im.width * scale)), im.height), Image.LANCZOS)
    if shear:
        im = im.transform((im.width + round(shear * base), im.height), Image.AFFINE,
                          (1, shear, -shear * base, 0, 1, 0), Image.BICUBIC)
    return im, base


def draw_lines(size, lines):
    """lines: (text, font, cap, x, baseline y, max width or 0, center?) -> alpha mask (float, 0..1) at size."""
    w, h = size
    mask = Image.new("L", (w * SS, h * SS), 0)
    for text, font, cap, x, y, max_width, center in lines:
        im, base = line_image(text, font, cap, max_width)
        ink = im.getbbox()
        left = x * SS - 2 * SS if not center else (w * SS - (ink[2] - ink[0])) // 2 - ink[0]
        mask.paste(255, (left, y * SS - base), im)
    return np.asarray(mask.resize(size, Image.BOX)).astype(np.float32) / 255


def shadowed(base, mask, offset=4, blur=1.6, depth=0.3):
    """Black text with the plates' soft shadow down-right (the plate darkened to about 70%)."""
    h, w = mask.shape
    sh = Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(3))
    sh = np.asarray(sh.filter(ImageFilter.GaussianBlur(blur))).astype(np.float32) / 255
    shadow = np.zeros_like(mask)
    shadow[offset:, offset:] = sh[:h - offset, :w - offset]
    rgb = base[..., :3].astype(np.float32) * (1 - depth * shadow[..., None]) * (1 - mask[..., None])
    out = base.copy()
    out[..., :3] = np.clip(rgb + 0.5, 0, 255).astype(np.uint8)
    return out


# The chrome of the VS titles, measured on the ROM's English ones: the light of each row inside the letters (dark
# band across the middle), a black top edge, a white bottom edge with a faint glow under it, the left edges dark and
# the right ones light.
CHROME_ROWS = [119] * 5 + [119, 127, 136, 136, 128, 119, 119, 119, 110, 102, 85, 68, 60, 51, 51, 51, 68, 85, 102, 110,
                           119, 119, 119, 128, 136, 136, 128, 119, 119, 119, 119, 119, 119]


def chrome(mask):
    h, w = mask.shape
    solid = mask >= 0.5

    def shifted(dy, dx):
        s = np.zeros_like(solid)
        s[max(dy, 0):h + min(dy, 0), max(dx, 0):w + min(dx, 0)] = solid[max(-dy, 0):h - max(dy, 0),
                                                                        max(-dx, 0):w - max(dx, 0)]
        return s

    above, above2, below = shifted(1, 0), shifted(2, 0), shifted(-1, 0)
    left, right = shifted(0, 1), shifted(0, -1)
    light = np.array(CHROME_ROWS[:h], np.float32)[:, None].repeat(w, 1)
    light = np.where(solid & ~left, light * 0.45, light)
    light = np.where(solid & ~right, np.maximum(light, 225), light)
    light = np.where(solid & above & ~above2, np.minimum(light, 85), light)
    light = np.where(solid & ~above, 10, light)
    light = np.where(solid & ~below, 255, light)
    edge = (mask > 0) & ~solid
    light = np.where(edge & below, 25, light)
    light = np.where(edge & ~below & right, 40, light)
    light = np.where(edge & ~below & left & ~right, 190, light)
    glow = ~solid & above
    light = np.where(glow, 204, light)
    alpha = np.where(glow, np.maximum(mask, 119 / 255), mask)
    out = np.zeros((h, w, 4), np.uint8)
    out[..., :3] = np.clip(light, 0, 255)[..., None]
    out[..., 3] = np.clip(alpha * 255 + 0.5, 0, 255)
    return out


def vs_title(text, font, size=(320, 37), cap=28, baseline=32, shear=0.23, condense=0.9):
    """A VS title, its letters centered in the picture (the game draws the picture centered)."""
    w, h = size
    im, base = line_image(text, font, cap, w - 6, shear=shear, condense=condense)
    ink = im.getbbox()
    mask = Image.new("L", (w * SS, h * SS), 0)
    mask.paste(255, ((w * SS - (ink[2] - ink[0])) // 2 - ink[0], baseline * SS - base), im)
    return chrome(np.asarray(mask.resize(size, Image.BOX)).astype(np.float32) / 255)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    rom = pathlib.Path(sys.argv[1]).read_bytes()
    fonts = pathlib.Path(sys.argv[2]) / "ofl"
    out = pathlib.Path(sys.argv[3]) if len(sys.argv) > 3 else \
        pathlib.Path(__file__).resolve().parents[2] / "assets/textures/mobile_stadium"
    out.mkdir(parents=True, exist_ok=True)
    rounded = str(fonts / "mplusrounded1c/MPLUSRounded1c-Black.ttf")
    rounded_bold = str(fonts / "mplusrounded1c/MPLUSRounded1c-Bold.ttf")
    rounded_small = str(fonts / "mplusrounded1c/MPLUSRounded1c-ExtraBold.ttf")
    condensed = str(fonts / "barlowcondensed/BarlowCondensed-Black.ttf")
    hangul = str(fonts / "jua/Jua-Regular.ttf")
    hangul_vs = str(fonts / "blackhansans/BlackHanSans-Regular.ttf")

    welcome_plate = plate(rom_texture(rom, 0xFD, 0), 8, 8, 9, 10)  # 160x142
    header_plate = plate(rom_texture(rom, 0xFE, 0), 8, 7, 8, 0)    # 152x44; its right end is entry 1, kept
    for lang, t in TEXT.items():
        korean = lang == "ko"
        big, bold, small = (hangul,) * 3 if korean else (rounded, rounded_bold, rounded_small)
        # the first big line stops short of Pikachu (x 113 and up, rows 8-72)
        small_cap = 7 if korean else 6  # Hangul at the Latin size loses its strokes
        welcome = draw_lines((160, 142), [
            (t["welcome"], bold, 9, 11, 17, 98, False),
            (t["line1"], big, 22, 10, 62, 100, False),
            (t["line2"], big, 22, 10, 100, 138, False),
            (t["small1"], small, small_cap, 10, 121, 140, False),
            (t["small2"], small, small_cap, 10, 132, 140, False),
        ])
        Image.fromarray(shadowed(welcome_plate, welcome)).save(out / f"welcome_{lang}.png")
        header = draw_lines((152, 44), [(t["header"], big, 19, 11, 31, 134, False)])
        Image.fromarray(shadowed(header_plate, header)).save(out / f"header_{lang}.png")
        vs = vs_title(t["vs"], hangul_vs if korean else condensed)
        Image.fromarray(vs).save(out / f"vs_title_{lang}.png")
    print("wrote", out)


if __name__ == "__main__":
    main()
