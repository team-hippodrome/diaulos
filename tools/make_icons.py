#!/usr/bin/env python3 -I
"""Makes the desktop icons from tools/launcher/assets/diaulos_badge.png (1024 px, the blue "2" badge of the Diaulos
logo, cut out on a transparent background): tools/launcher/assets/diaulos.png (256 px, AppImage),
tools/launcher/assets/diaulos.ico (16-256 px, the Windows executable) and tools/macos/AppIcon.png (1024 px canvas,
the badge at 824 px inside the macOS margin). Needs Pillow.

Usage: tools/make_icons.py
"""
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "tools", "launcher", "assets")


def main():
    badge = Image.open(os.path.join(ASSETS, "diaulos_badge.png")).convert("RGBA")
    small = badge.resize((256, 256), Image.LANCZOS)
    small.save(os.path.join(ASSETS, "diaulos.png"))
    small.save(os.path.join(ASSETS, "diaulos.ico"), sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
    canvas = Image.new("RGBA", (1024, 1024), (0, 0, 0, 0))
    canvas.paste(badge.resize((824, 824), Image.LANCZOS), (100, 100))
    canvas.save(os.path.join(ROOT, "tools", "macos", "AppIcon.png"))


if __name__ == "__main__":
    main()
