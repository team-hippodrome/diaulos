"""Builds reflective-water.glb from the sky painting (sky.py): the upper half of a sphere, in 16 x 2 pieces with a texture
of 512 x 512 each. The port draws only the pieces in view, and one of up to a megabyte is read the fastest.
Usage: python3 reflective_water.py sky.png reflective-water.glb"""
import io, json, struct, sys
import numpy as np
from PIL import Image

SLICES, LEVELS, COLUMNS, ROWS = 16, 2, 4, 6
sky = Image.open(sys.argv[1]).convert("RGB")
width, height = sky.width // SLICES, sky.height // LEVELS
blob, views, accessors, images, primitives = bytearray(), [], [], [], []

def view(data):
    blob.extend(b"\0" * (-len(blob) % 4))
    views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)})
    blob.extend(data)
    return len(views) - 1

def accessor(a, kind, ctype):
    entry = {"bufferView": view(a.tobytes()), "componentType": ctype, "count": len(a), "type": kind}
    if kind == "VEC3":
        entry["min"], entry["max"] = a.min(0).tolist(), a.max(0).tolist()
    accessors.append(entry)
    return len(accessors) - 1

for piece in range(SLICES * LEVELS):
    s, level = piece % SLICES, piece // SLICES # level 0 stands on the horizon
    top = (LEVELS - 1 - level) * height
    file = io.BytesIO()
    sky.crop((s * width, top, (s + 1) * width, top + height)).save(file, "JPEG", quality=90, subsampling=0)
    images.append({"bufferView": view(file.getvalue()), "mimeType": "image/jpeg"})
    r, c = [a.ravel() for a in np.meshgrid(np.arange(ROWS + 1) / ROWS, np.arange(COLUMNS + 1) / COLUMNS, indexing="ij")]
    up, around = (level + r) / LEVELS * np.pi / 2, (s + c) / SLICES * 2 * np.pi
    place = np.stack([np.cos(up) * np.sin(around), np.sin(up), np.cos(up) * np.cos(around)], 1).astype("<f4")
    # half a texel in from the edges, where the texture would wrap round to its other side
    uv = np.stack([(c * (width - 1) + 0.5) / width, ((1 - r) * (height - 1) + 0.5) / height], 1).astype("<f4")
    corner = np.array([[y * (COLUMNS + 1) + x for x in range(COLUMNS)] for y in range(ROWS)]).ravel()
    a, b, d, e = corner, corner + 1, corner + COLUMNS + 1, corner + COLUMNS + 2
    faces = np.concatenate([np.stack([a, d, b], 1), np.stack([b, d, e], 1)]).ravel().astype("<u2")
    primitives.append({"attributes": {"POSITION": accessor(place, "VEC3", 5126), "NORMAL": accessor(-place, "VEC3", 5126),
                                      "TEXCOORD_0": accessor(uv, "VEC2", 5126)},
                       "indices": accessor(faces, "SCALAR", 5123), "material": piece})

document = {
    "asset": {"version": "2.0", "generator": "reflective_water.py"}, "scene": 0, "scenes": [{"nodes": [0]}],
    "nodes": [{"name": "sky", "mesh": 0}], "meshes": [{"name": "sky", "primitives": primitives}],
    "materials": [{"name": f"sky {s}", "extensions": {"KHR_materials_unlit": {}}, "pbrMetallicRoughness": {
        "baseColorTexture": {"index": s}, "metallicFactor": 0, "roughnessFactor": 1}} for s in range(SLICES * LEVELS)],
    "textures": [{"source": s, "sampler": 0} for s in range(SLICES * LEVELS)], "samplers": [{"wrapS": 33071, "wrapT": 33071}],
    "images": images, "extensionsUsed": ["KHR_materials_unlit"], "bufferViews": views, "accessors": accessors}
blob.extend(b"\0" * (-len(blob) % 4))
document["buffers"] = [{"byteLength": len(blob)}]
text = json.dumps(document, separators=(",", ":")).encode()
text += b" " * (-len(text) % 4)
with open(sys.argv[2], "wb") as f:
    f.write(struct.pack("<III", 0x46546C67, 2, 28 + len(text) + len(blob)))
    f.write(struct.pack("<II", len(text), 0x4E4F534A) + text + struct.pack("<II", len(blob), 0x004E4942) + bytes(blob))
print(sys.argv[2], round((28 + len(text) + len(blob)) / 1e6, 2), "MB")
