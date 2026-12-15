"""Print objects, bounds and materials of a downloaded model (fbx/obj/blend).

D:\\blender.exe --background --factory-startup --python Tools/blender/rh_inspect.py -- <file>
"""
import os
import sys

import bpy
from mathutils import Vector

path = sys.argv[sys.argv.index("--") + 1]
ext = os.path.splitext(path)[1].lower()
if ext == ".blend":
    bpy.ops.wm.open_mainfile(filepath=path)
else:
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    if ext == ".fbx":
        bpy.ops.import_scene.fbx(filepath=path)
    elif ext == ".obj":
        bpy.ops.wm.obj_import(filepath=path)
    elif ext in (".glb", ".gltf"):
        bpy.ops.import_scene.gltf(filepath=path)

meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
lo = Vector((1e9, 1e9, 1e9))
hi = -lo
print("RHI file", path)
for o in meshes:
    pts = [o.matrix_world @ Vector(c) for c in o.bound_box]
    a = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    b = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    lo = Vector(map(min, lo, a))
    hi = Vector(map(max, hi, b))
    print("RHI obj %-40s verts=%6d size=(%.3f %.3f %.3f) min=(%.3f %.3f %.3f) mats=%s" % (
        o.name, len(o.data.vertices), *(b - a), *a, [m.name for m in o.data.materials if m]))
print("RHI total objs=%d size=(%.3f %.3f %.3f) min=(%.3f %.3f %.3f) unit_scale=%s" % (
    len(meshes), *(hi - lo), *lo, bpy.context.scene.unit_settings.scale_length))
