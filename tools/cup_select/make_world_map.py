#!/usr/bin/env python3
"""Draws the world map of mods/world-tour, a 16:9 picture with Japan enlarged in a box, and prints where its places are.

Usage: make_world_map.py <ne_50m_land.geojson> <ne_50m_lakes.geojson> <out.png>

The coasts are Natural Earth's (https://www.naturalearthdata.com, public domain), from
https://github.com/nvkelso/natural-earth-vector/tree/master/geojson. Needs Pillow.
"""
import json, math, sys
from PIL import Image, ImageDraw, ImageFilter

WIDTH, HEIGHT, FINE = 1920, 1080, 2  # drawn FINE times as large, then scaled down
SEA, SHALLOW, LINE = (38, 92, 158), (62, 128, 190), (54, 106, 170)
COAST, FRAME = (44, 74, 52), (250, 244, 220)
# Land by latitude: (degrees from the equator, color)
LAND = [(0, (72, 150, 70)), (14, (112, 164, 76)), (26, (206, 184, 112)), (38, (122, 170, 84)), (56, (84, 138, 88)),
        (68, (196, 208, 204)), (90, (240, 244, 248))]
# place: longitude, latitude, in the box
PLACES = {"kanto": (139.7, 35.7, True), "johto": (135.5, 34.8, True), "sinnoh": (142.8, 43.4, True), "unova": (-74.0, 40.7, False),
          "alola": (-157.0, 20.6, False), "galar": (-1.5, 54.0, False), "kalos": (4.5, 46.0, False),
          "paldea": (-3.9, 39.8, False), "hoenn": (127.9, 26.5, False)}


def mercator(lat):
    return math.degrees(math.log(math.tan(math.radians(45 + max(-85, min(85, lat)) / 2))))


class View:
    """Longitudes from `west` on and latitudes down from `north`, `scale` pixels a degree, in the box (x, y, w, h)."""

    def __init__(self, west, north, scale, box):
        self.west, self.top, self.scale, self.box = west, mercator(north), scale, box

    def at(self, lon, lat):
        return self.box[0] + ((lon - self.west) % 360) * self.scale, self.box[1] + (self.top - mercator(lat)) * self.scale

    def draw(self, land, lakes):
        x, y, w, h = (round(v * FINE) for v in self.box)
        mask = Image.new("L", (w, h))
        draw = ImageDraw.Draw(mask)
        for shapes, value in ((land, 255), (lakes, 0)):
            for ring, hole in shapes:
                # unrolled, so that a coast over the map's edge goes on past it, and drawn on both sides
                points, last = [], None
                for lon, lat in ring:
                    lon -= self.west
                    if last is not None:
                        lon += 360 * round((last - lon) / 360)
                    last = lon
                    points.append((lon, (self.top - mercator(lat)) * self.scale * FINE))
                for turn in range(-2, 3):
                    draw.polygon([((lon + 360 * turn) * self.scale * FINE, py) for lon, py in points], fill=0 if hole else value)
        ground = Image.new("RGB", (1, h))
        for py in range(h):
            lat = abs(math.degrees(2 * math.atan(math.exp(math.radians(self.top - py / FINE / self.scale)))) - 90)
            for (a, ca), (b, cb) in zip(LAND, LAND[1:]):
                if a <= lat <= b:
                    ground.putpixel((0, py), tuple(round(p + (q - p) * (lat - a) / (b - a)) for p, q in zip(ca, cb)))
        picture = Image.new("RGB", (w, h), SEA)
        lines = ImageDraw.Draw(picture)
        for degree in range(0, 360, 15):
            px = ((degree - self.west) % 360) * self.scale * FINE
            lines.line((px, 0, px, h), fill=LINE, width=FINE)
        for degree in range(-75, 90, 15):
            py = (self.top - mercator(degree)) * self.scale * FINE
            lines.line((0, py, w, py), fill=LINE, width=FINE)
        near = mask.filter(ImageFilter.GaussianBlur(9 * FINE)).point(lambda v: min(255, v * 3))
        picture.paste(SHALLOW, mask=near)
        picture.paste(COAST, mask=mask.filter(ImageFilter.MaxFilter(2 * FINE + 1)))
        picture.paste(ground.resize((w, h)), mask=mask)
        return picture, (x, y)


def rings(path, least):
    """The coasts that are at least `least` degrees wide or high, with whether each is a hole."""
    found = []
    for feature in json.load(open(path))["features"]:
        shape = feature["geometry"]
        for polygon in [shape["coordinates"]] if shape["type"] == "Polygon" else shape["coordinates"]:
            found += [(ring, index > 0) for index, ring in enumerate(polygon)
                      if max(max(axis) - min(axis) for axis in zip(*(point[:2] for point in ring))) >= least]
    return sorted(found, key=lambda entry: entry[1])


def main(land_file, lakes_file, out):
    land, lakes = rings(land_file, 0.4), rings(lakes_file, 2.5)
    world = View(-30, 79, WIDTH / 360, (0, 0, WIDTH, HEIGHT))
    japan = View(128.5, 46.5, 19, (1010, 115, 340, 420))
    picture, _ = world.draw(land, lakes)
    draw = ImageDraw.Draw(picture)
    x, y, w, h = japan.box
    # what the box shows, and lines from there to it
    west, north = world.at(128.5, 46.5)
    size = japan.scale / world.scale
    small = (west, north, west + w / size, north + h / size)
    for a, b in (((small[2], small[1]), (x, y)), ((small[2], small[3]), (x, y + h))):
        draw.line([v * FINE for v in (*a, *b)], fill=FRAME, width=2 * FINE)
    draw.rectangle([v * FINE for v in small], outline=FRAME, width=2 * FINE)
    inset, place = japan.draw(land, lakes)
    picture.paste(inset, place)
    draw.rectangle([v * FINE for v in (x, y, x + w, y + h)], outline=FRAME, width=4 * FINE)
    picture = picture.resize((WIDTH, HEIGHT), Image.LANCZOS)
    picture.quantize(128, dither=Image.Dither.NONE).save(out, optimize=True)
    for name, (lon, lat, boxed) in PLACES.items():
        px, py = (japan if boxed else world).at(lon, lat)
        print(f'{name}: "x": {round(px)}, "y": {round(py)}')


main(*sys.argv[1:])
