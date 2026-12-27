"""Draco Meteor's meteors, made in Blender from the rocks and the fire of Ancient Power.

First save the pieces from your own ROM (tools/effect_models/README.md):
    node effect_export.js <rom> ancientpower pieces
Then, with Blender 4.2 or later:
    blender -b -P draco_meteor.py -- pieces/ancientpower-startup-2.glb draco-meteor.glb

Units are the game's (a Pokemon is 40 to 100 tall), 30 frames a second. The middle is the ground under the target and
the front (-Y) is where the user stands. The rocks and textures come from the game: do not share the .glb this writes.
"""
import math
import random
import sys

import bpy
from mathutils import Matrix, Vector

source, target = (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])[:2]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.fps = 30
bpy.ops.import_scene.gltf(filepath=source)
found = [o for o in scene.objects if o.type == "MESH"]
rocks = sorted((o for o in found if o.data.materials[0].surface_render_method == "DITHERED"), key=lambda o: len(o.data.vertices))
light = max((o for o in found if o not in rocks), key=lambda o: o.dimensions.z / max(o.dimensions.x, 1e-6))


def picture(obj):
    return next(n.image for n in obj.data.materials[0].node_tree.nodes if n.type == "TEX_IMAGE")


def centered(mesh):
    """A copy with its middle at 0 and a radius of 1."""
    mesh = mesh.copy()
    points = [v.co for v in mesh.vertices]
    middle = sum(points, Vector()) / len(points)
    mesh.transform(Matrix.Scale(1 / max((p - middle).length for p in points), 4) @ Matrix.Translation(-middle))
    return mesh


def glowing(name, image, shape, tint=(1, 1, 1)):
    """Shines by itself; `shape` gives (height 0..1, alpha) from the bottom of the picture to its top."""
    size, (w, h) = 64, image.size if image else (1, 1)
    old, new = list(image.pixels) if image else [1.0] * 4, []
    for y in range(size):
        t = y / (size - 1)
        (t0, a0), (t1, a1) = next((p, q) for p, q in zip(shape, shape[1:]) if t <= q[0])
        alpha = a0 + (a1 - a0) * (t - t0) / (t1 - t0)
        for x in range(size):
            at = 4 * ((y * h // size) * w + x * w // size)
            new += [old[at] * tint[0], old[at + 1] * tint[1], old[at + 2] * tint[2], alpha]
    made = bpy.data.images.new(name, size, size, alpha=True)
    made.alpha_mode = "CHANNEL_PACKED"
    made.pixels = new
    made.pack()
    m = bpy.data.materials.new(name)
    m.surface_render_method = "BLENDED"
    nodes, link = m.node_tree.nodes, m.node_tree.links.new
    nodes.clear()
    tex, out, clear = nodes.new("ShaderNodeTexImage"), nodes.new("ShaderNodeOutputMaterial"), nodes.new("ShaderNodeBsdfTransparent")
    mix, seen, camera = nodes.new("ShaderNodeMixShader"), nodes.new("ShaderNodeMixShader"), nodes.new("ShaderNodeLightPath")
    shine = nodes.new("ShaderNodeEmission")
    tex.image = made
    link(tex.outputs["Color"], shine.inputs["Color"])
    # the glTF add-on writes these nodes as KHR_materials_unlit
    link(camera.outputs["Is Camera Ray"], seen.inputs["Fac"])
    link(shine.outputs[0], seen.inputs[2])
    link(tex.outputs["Alpha"], mix.inputs["Fac"])
    link(clear.outputs[0], mix.inputs[1])
    link(seen.outputs[0], mix.inputs[2])
    link(mix.outputs[0], out.inputs["Surface"])
    return m


def lathe(name, rings, sides, material):
    """A shape turned around Z. rings: (height, radius), from the bottom of the picture to its top."""
    points = [(r * math.cos(2 * math.pi * s / sides), r * math.sin(2 * math.pi * s / sides), z) for z, r in rings for s in range(sides + 1)]
    faces = [(i * (sides + 1) + s, i * (sides + 1) + s + 1, (i + 1) * (sides + 1) + s + 1, (i + 1) * (sides + 1) + s) for i in range(len(rings) - 1) for s in range(sides)]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(points, [], faces)
    uv = mesh.uv_layers.new(name="UVMap")
    for loop in mesh.loops:
        ring, side = divmod(loop.vertex_index, sides + 1)
        uv.data[loop.index].uv = (2 * side / sides, 0.01 + 0.98 * ring / (len(rings) - 1))
    mesh.materials.append(material)
    return mesh


trail = glowing("trail", picture(light), [(0, 0), (0.12, .35), (0.4, .8), (1, 0)])
burst = glowing("burst", picture(light), [(0, .95), (0.45, .8), (1, 0)])
wave = glowing("wave", None, [(0, 0), (0.6, .95), (1, 0)], (1, .72, .35))
big, pieces = centered(rocks[-1].data), [centered(o.data) for o in rocks[:-1]]
# around a rock of radius 1 that falls toward -Z
flame = lathe("flame", [(-0.7, 1.0), (0.1, 1.3), (1.4, 1.25), (3.5, 0.8), (7.5, 0.1)], 10, trail)
core = lathe("core", [(0.35, 1.0), (1.0, 0.95), (2.0, 0.65), (4.8, 0.08)], 8, trail)
ring = lathe("ring", [(0, 0.62), (0.1, 0.85), (0, 1)], 20, wave)
blast = lathe("blast", [(0, 0.45), (0.45, 0.6), (1.0, 0.85), (1.5, 1.25)], 12, burst)  # a crown of fire thrown up
heart = lathe("heart", [(0, 0.5), (0.7, 0.4), (1.5, 0.3), (2.3, 0.12)], 8, burst)
for o in list(scene.objects):
    bpy.data.objects.remove(o)


def add(name, mesh, parent=None):
    o = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(o)
    o.parent = parent
    o.rotation_mode = "XYZ"
    return o


def key(o, frame, place=None, turn=None, size=None):
    for path, value in (("location", place), ("rotation_euler", turn), ("scale", size)):
        if value is not None:
            setattr(o, path, value if hasattr(value, "__len__") else (value,) * 3)
            o.keyframe_insert(path, frame=frame)


NONE = 0.0001
FALL = 13
# frame it starts to fall, where it lands (x, y), radius; the last one lands on the target
METEORS = [(0, (54, -18), 14), (6, (-50, 12), 15), (12, (22, -54), 13), (17, (-34, -36), 15), (22, (46, 36), 14), (28, (0, 0), 27)]
random.seed(6)
for n, (start, land, radius) in enumerate(METEORS):
    land, hit = Vector((*land, 0)), start + FALL
    way = Vector((-0.42 if n % 2 else 0.42, -0.3, 1)).normalized()  # where it comes from
    fall = add(f"meteor {n + 1}", None)
    fall.rotation_euler = way.to_track_quat("Z", "Y").to_euler()
    key(fall, start, land + way * 330)
    key(fall, hit, land + way * radius * 0.3)
    key(fall, max(start - 1, 0), size=radius if start == 0 else NONE)
    key(fall, start, size=radius)
    key(fall, hit, size=radius)
    key(fall, hit + 1, size=NONE)
    rock = add(f"rock {n + 1}", big, fall)
    key(rock, start, turn=(0, 0, 0))
    key(rock, hit, turn=(5 + n, 3, 2))
    for mesh, turns in ((flame, 3), (core, -4)):
        o = add(f"{mesh.name} {n + 1}", mesh, fall)
        key(o, start, turn=(0, 0, 0))
        key(o, hit, turn=(0, 0, turns))
    wide = radius * 2.6
    for mesh, last, size in ((ring, 13, wide * 1.7), (blast, 12, wide), (heart, 9, wide)):
        o = add(f"{mesh.name} {n + 1}", mesh)
        key(o, max(hit - 1, 0), land + Vector((0, 0, 0.6 + 0.15 * n)), size=NONE)
        key(o, hit + 1, size=size * 0.55)
        key(o, hit + last // 2, size=size)
        key(o, hit + last, size=size * 1.4 if mesh is ring else (size * 1.5, size * 1.5, size * 0.1))
        key(o, hit + last + 1, size=NONE)
    count = 8 if n == len(METEORS) - 1 else 4
    for i in range(count):
        o, angle = add(f"piece {n + 1}.{i + 1}", pieces[(n + i) % len(pieces)]), 2 * math.pi * (i + random.random() * 0.6) / count
        out, up, size = random.uniform(1.6, 3.2) * (radius / 12) ** 0.5, random.uniform(4.5, 6.5), radius * random.uniform(0.28, 0.48)
        key(o, max(hit - 1, 0), size=NONE)
        key(o, hit, turn=(0, 0, 0), size=size)
        for f in range(0, 21, 2):  # thrown up, and down again
            key(o, hit + f, land + Vector((math.cos(angle) * out * f, math.sin(angle) * out * f, max(size, size + up * f - 0.32 * f * f))))
        key(o, hit + 20, turn=(random.uniform(-9, 9), random.uniform(-9, 9), 0), size=size)
        key(o, hit + 24, size=NONE)
last = max(m[0] for m in METEORS) + FALL + 26
scene.frame_start, scene.frame_end = 0, last
for action in bpy.data.actions:
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for point in curve.keyframe_points:
                        point.interpolation = "LINEAR"
bpy.ops.export_scene.gltf(filepath=target, export_animation_mode="SCENE", export_anim_scene_split_object=False, export_frame_range=True, export_force_sampling=True, export_optimize_animation_size=True,
                          export_vertex_color="NONE")
triangles = sum(len(p.vertices) - 2 for o in scene.objects if o.type == "MESH" for p in o.data.polygons)
print(f"{target}: {triangles} triangles, {last + 1} frames")
