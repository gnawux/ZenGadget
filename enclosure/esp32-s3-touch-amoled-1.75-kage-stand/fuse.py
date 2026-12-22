import pickle
import sys

import bpy

b = bpy
b.ops.wm.read_factory_settings(use_empty=True)
with open(sys.argv[-3], "rb") as stream:
    v, f = pickle.load(stream)
m = b.data.meshes.new("Kage-III")
m.from_pydata(v, [], f)
o = b.data.objects.new("Ninja", m)
b.context.collection.objects.link(o)
b.context.view_layer.objects.active = o
o.select_set(True)
m.remesh_voxel_size = float(sys.argv[-1])
m.use_remesh_preserve_volume = False
b.ops.object.voxel_remesh()
mod = o.modifiers.new("silk", "SMOOTH")
mod.factor = 0.8
mod.iterations = 4
b.ops.object.modifier_apply(modifier=mod.name)
b.ops.wm.stl_export(filepath=sys.argv[-2])
