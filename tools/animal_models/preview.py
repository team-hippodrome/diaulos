"""Pictures of a .glb in chosen clips and frames, drawn by Blender: preview.py model.glb out.png Clip:frame[:yaw] ..."""
import sys

import bpy
import numpy as np
from mathutils import Vector
from PIL import Image

path, out, shots = sys.argv[1], sys.argv[2], sys.argv[3:]
hide = [a[1:] for a in shots if a.startswith("-")]
size = 480
shots = [a for a in shots if not a.startswith("-")]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.render.fps = 30
bpy.ops.import_scene.gltf(filepath=path)
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.samples = 12
sc.cycles.use_denoising = False
sc.cycles.max_bounces = 2
sc.render.resolution_x = sc.render.resolution_y = size
sc.view_settings.view_transform = "Standard"
world = bpy.data.worlds.new("w")
sc.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.62, 0.7, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 0.9
sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
sun.data.energy = 2.2
sun.rotation_euler = (0.7, 0.2, 0.5)
sc.collection.objects.link(sun)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
meshes = [o for o in bpy.data.objects if o.type == "MESH" and o.parent == arm or o.type == "MESH" and any(m.type == "ARMATURE" for m in o.modifiers)]
for o in bpy.data.objects:
    if o.type == "MESH" and o not in meshes:
        o.hide_render = True
for o in meshes:
    o.hide_render = o.name in hide
bpy.ops.mesh.primitive_plane_add(size=40)
floor = bpy.context.object
mat = bpy.data.materials.new("f")
mat.use_nodes = True
mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.45, 0.43, 0.38, 1)
floor.data.materials.append(mat)
clips = {a.name: a for a in bpy.data.actions}


def pose(clip, frame):
    a = next(v for k, v in clips.items() if k == clip or k.startswith(clip + "_") or k.startswith(clip + "."))
    for b in arm.pose.bones: # what the clip doesn't move is at rest
        b.matrix_basis.identity()
    arm.animation_data_create()
    for t in arm.animation_data.nla_tracks:
        t.mute = True
    arm.animation_data.action = a
    if getattr(a, "slots", None):
        arm.animation_data.action_slot = a.slots[0]
    sc.frame_set(int(frame))


def box():
    dg = bpy.context.evaluated_depsgraph_get()
    pts = []
    for o in meshes:
        if not o.hide_render:
            e = o.evaluated_get(dg)
            me = e.to_mesh()
            a = np.zeros(len(me.vertices) * 3)
            me.vertices.foreach_get("co", a)
            m = np.array(e.matrix_world)
            pts.append(a.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3])
    p = np.concatenate(pts)
    return p.min(0), p.max(0)


tiles = []
centre = None
for s in shots:
    parts = s.split(":")
    pose(parts[0], parts[1])
    yaw, pitch = (float(parts[2]) if len(parts) > 2 else 35), (float(parts[3]) if len(parts) > 3 else 15)
    zoom = float(parts[4]) if len(parts) > 4 else 1
    lo, hi = box()
    if centre is None or zoom != 1:
        centre, radius = (lo + hi) / 2, np.linalg.norm(hi - lo) / 2
    print(s, "box (glTF x, y, z):", lo[0].round(3), lo[2].round(3), (-hi[1]).round(3), "to", hi[0].round(3), hi[2].round(3), (-lo[1]).round(3))
    c = Vector(centre)
    if zoom != 1: # look at the head: the front (+Z in glTF is -Y here)
        c = Vector((centre[0], lo[1] + (hi[1] - lo[1]) * 0.15, lo[2] + (hi[2] - lo[2]) * 0.6))
    y, p = np.radians(yaw), np.radians(pitch)
    d = Vector((np.sin(y) * np.cos(p), -np.cos(y) * np.cos(p), np.sin(p)))
    cam.location = c + d * radius * 4.2 / zoom
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.lens = 60
    sc.render.filepath = "/tmp/_shot.png"
    bpy.ops.render.render(write_still=True)
    tiles.append(Image.open("/tmp/_shot.png").convert("RGB").copy())
cols = min(4, len(tiles))
rows = (len(tiles) + cols - 1) // cols
sheet = Image.new("RGB", (cols * size, rows * size))
for i, t in enumerate(tiles):
    sheet.paste(t, (i % cols * size, i // cols * size))
sheet.save(out)
