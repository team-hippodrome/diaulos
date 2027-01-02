#!/usr/bin/env python3
"""Draws the banners of mods/world-tour: a ribbon with the region's name for each of its places.

  make_banners.py <bold .ttf font> <folder for the .png files>

The ones in the repository use DejaVu Sans Bold, whose license allows it. Needs Pillow.
"""
import pathlib
import sys

from PIL import Image, ImageDraw, ImageFont

REGIONS = {
    "kanto": ("#c8342c", "#7e1a18"), "johto": ("#c99a1e", "#7c5a0c"), "hoenn": ("#1f9a66", "#0e5a3c"),
    "sinnoh": ("#4a6fc4", "#263f7c"), "unova": ("#4d5563", "#262b34"), "kalos": ("#3a5fd0", "#1c3484"),
    "alola": ("#e0702a", "#8c3c10"), "galar": ("#8a3fa8", "#4f1f66"), "paldea": ("#b0305c", "#6a1534"),
}
W, H, DRAWN = 440, 110, 4  # drawn four times as large, for smooth edges


def banner(name, front, back, font_file):
    s = DRAWN
    image = Image.new("RGBA", (W * s, H * s))
    draw = ImageDraw.Draw(image)
    for side in (0, 1):  # the ends, folded behind
        ends = [(4, 30), (90, 30), (90, 104), (4, 104), (26, 67)]
        draw.polygon([((W - x if side else x) * s, y * s) for x, y in ends], fill=back)
    draw.rectangle((50 * s, 8 * s, (W - 50) * s, 84 * s), fill=front)
    for y in (14, 76):
        draw.rectangle((50 * s, y * s, (W - 50) * s, (y + 2) * s), fill="#ffffffc0")
    font = ImageFont.truetype(font_file, 46 * s)
    draw.text((W * s / 2, 46 * s), name, font=font, fill="white", anchor="mm", stroke_width=2 * s, stroke_fill=back)
    return image.resize((W, H), Image.LANCZOS)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    folder = pathlib.Path(sys.argv[2])
    folder.mkdir(parents=True, exist_ok=True)
    for region, (front, back) in REGIONS.items():
        banner(region.upper(), front, back, sys.argv[1]).save(folder / (region + ".png"), optimize=True)
