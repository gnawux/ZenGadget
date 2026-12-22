"""Run in Blender to preview the printable mesh with a nominal case."""

import sys
from math import cos, pi, sin
from pathlib import Path

import bpy as b
from mathutils import Vector

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
from dimensions import CASES, CENTER, LEAN

model, size = sys.argv[-2:]
radius, depth, _ = CASES[model]
silver = model == "1.75C"
b.ops.wm.read_factory_settings(use_empty=True)
s = b.context.scene
s.render.engine = "CYCLES"
s.cycles.samples = 5 if int(size) < 800 else 28
s.cycles.use_denoising = True
s.render.resolution_x = s.render.resolution_y = int(size)
s.world = b.data.worlds.new("Studio")
s.world.color = (0.29, 0.29, 0.32)
s.view_settings.look = "AgX - Medium High Contrast"


def mat(name, c, rough=0.42, metal=0):
    m = b.data.materials.new(name)
    m.use_nodes = True
    sh = m.node_tree.nodes.get("Principled BSDF")
    sh.inputs[0].default_value = (*c, 1)
    sh.inputs["Roughness"].default_value = rough
    sh.inputs["Metallic"].default_value = metal
    return m


def aim(obj, target):
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()


b.ops.wm.stl_import(filepath=str(here / f"Kage-{model}.stl"))
o = b.context.object
b.ops.object.shade_smooth()
o.data.materials.append(mat("Graphite", (0.025, 0.032, 0.045), 0.4, 0.07))
b.ops.mesh.primitive_plane_add(size=6000)
b.context.object.data.materials.append(mat("Stone", (0.43, 0.406, 0.38)))
for pos, energy, width, tint in [
    ((-82, -99, 154), 345000, 87, (1, 0.94, 0.86)),
    ((90, -55, 100), 149000, 78, (0.78, 0.88, 1)),
    ((20, 66, 122), 410000, 49, (1, 0.94, 0.84)),
]:
    b.ops.object.light_add(type="AREA", location=pos)
    l = b.context.object
    l.data.energy = energy
    l.data.shape = "DISK"
    l.data.size = width
    l.data.color = tint
    aim(l, (0, -16, 40))

case = (
    mat("Aluminium", (0.52, 0.54, 0.58), 0.29, 0.7) if silver else mat("Black shell", (0.012, 0.014, 0.017), 0.35)
)
glass = mat("Bezel", (0.003, 0.004, 0.008), 0.21)
panel = mat("AMOLED", (0.001, 0.002, 0.003), 0.34)
tex = panel.node_tree.nodes.new("ShaderNodeTexImage")
tex.image = b.data.images.load(str(here / "screen.png"))
sh = panel.node_tree.nodes.get("Principled BSDF")
panel.node_tree.links.new(tex.outputs["Color"], sh.inputs["Emission Color"])
sh.inputs["Emission Strength"].default_value = 1.32
sh.inputs["Specular IOR Level"].default_value = 0.05

# A lathed proxy. Depth is measured towards the viewer here.
screen = []


def lathe(profile, material):
    n = 192
    verts = [(r * cos(i * 2 * pi / n), r * sin(i * 2 * pi / n), d) for r, d in profile for i in range(n)]
    faces = [
        (i, (i + 1) % n + n * (i // n), (i + 1) % n + n * (i // n + 1), i + n)
        for i in range(n * (len(profile) - 1))
    ]
    faces.extend([tuple(reversed(range(n))), tuple(range(len(verts) - n, len(verts)))])
    mesh = b.data.meshes.new(material.name)
    mesh.from_pydata(verts, [], faces)
    uv = mesh.uv_layers.new()
    for i, loop in enumerate(mesh.loops):
        x, y, _ = verts[loop.vertex_index]
        uv.data[i].uv = (0.5 + x / 43.76, 0.5 + y / 43.76)
    obj = b.data.objects.new(material.name, mesh)
    b.context.collection.objects.link(obj)
    obj.rotation_euler.x = pi / 2 - LEAN
    obj.location = CENTER
    obj.data.materials.append(material)
    for f in mesh.polygons:
        f.use_smooth = len(f.vertices) == 4
    screen.append(obj)


if silver:
    outline = [
        (19, -depth),
        (21.45, -7.45),
        (23.6, -6.84),
        (25.3, -5.6),
        (26.45, -4.13),
        (27.17, -2.6),
        (27.5, -0.5),
        (27.49, 0.7),
        (27.25, 2.39),
        (26.64, 4.17),
        (25.71, 5.59),
        (24.48, 6.63),
        (24.1, 6.64),
    ]
else:
    outline = [
        (25, -depth),
        (25.45, -5.92),
        (25.5, -5.62),
        (25.5, 4.51),
        (25.31, 5.14),
        (24.7, 5.52),
        (24.35, 5.55),
    ]
lathe(outline, case)
lathe(
    [
        (24.36, outline[-1][1] - 0.1),
        (24.39, outline[-1][1]),
        (23.91, depth - 0.36),
        (23.26, depth - 0.11),
        (22.33, depth - 0.02),
    ],
    glass,
)
lathe([(21.88, depth - 0.04), (21.88, depth)], panel)

b.ops.object.camera_add()
s.camera = b.context.object
s.camera.data.type = "ORTHO"


def show(name, pos, target=(0, -23, 48), span=132, loaded=True):
    for part in screen:
        part.hide_render = not loaded
    s.camera.location = pos
    aim(s.camera, target)
    s.camera.data.ortho_scale = span
    s.render.filepath = str(here / f"{model}-{name}.png")
    b.ops.render.render(write_still=True)


show("hero", (127, -231, 181))
if silver:
    show("open", (95, -230, 157), loaded=False)
    show("side", (227, -43, 85))
show("front", (0, -252, 156), target=(0, -23, 45), span=136)
