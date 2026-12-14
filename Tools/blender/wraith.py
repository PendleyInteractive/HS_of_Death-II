"""Model the thing in the house: a tall, gaunt, hunched figure with long arms, and export SM_Wraith.fbx.

Run headless:  D:\\blender.exe --background --factory-startup --python Tools/blender/wraith.py -- <out_dir>

Built from a skin-modifier skeleton, subdivided and lightly displaced so it reads as something
almost human. Origin between the feet at floor level, facing +X, about 2.35 m tall, matching the
placeholder figure it replaces. Material slots: Flesh (the body) and Eye (the two lit eyes).
"""
import math
import os
import sys

import bpy

OUT = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else os.path.join(os.getcwd(), "Saved", "Blender")
os.makedirs(OUT, exist_ok=True)

bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete()


def material(name):
    return bpy.data.materials.get(name) or bpy.data.materials.new(name)


# Joint name -> (position in metres, skin radius x, skin radius y)
J = {
    "pelvis": ((0.00, 0.00, 1.14), 0.12, 0.085),
    "spine": ((0.03, 0.00, 1.47), 0.085, 0.07),
    "chest": ((0.08, 0.00, 1.78), 0.14, 0.09),
    "neck": ((0.15, 0.00, 2.00), 0.04, 0.04),
    "head": ((0.19, 0.00, 2.16), 0.095, 0.08),
    "crown": ((0.19, 0.00, 2.31), 0.07, 0.06),
    "jaw": ((0.25, 0.00, 2.07), 0.045, 0.04),
}
for side, s in (("L", 1), ("R", -1)):
    J.update({
        "hip" + side: ((0.00, 0.11 * s, 1.09), 0.07, 0.07),
        "knee" + side: ((0.05, 0.13 * s, 0.60), 0.045, 0.045),
        "ankle" + side: ((0.00, 0.13 * s, 0.08), 0.032, 0.032),
        "toe" + side: ((0.17, 0.14 * s, 0.02), 0.03, 0.02),
        "shoulder" + side: ((0.09, 0.23 * s, 1.85), 0.05, 0.05),
        "elbow" + side: ((0.06, 0.30 * s, 1.33), 0.034, 0.034),
        "wrist" + side: ((0.10, 0.31 * s, 0.88), 0.024, 0.024),
        "hand" + side: ((0.13, 0.31 * s, 0.76), 0.03, 0.012),
        "finger" + side: ((0.17, 0.30 * s, 0.56), 0.008, 0.008),
    })
BONES = [("pelvis", "spine"), ("spine", "chest"), ("chest", "neck"), ("neck", "head"), ("head", "crown"), ("head", "jaw")]
for side in "LR":
    BONES += [("pelvis", "hip" + side), ("hip" + side, "knee" + side), ("knee" + side, "ankle" + side),
              ("ankle" + side, "toe" + side), ("chest", "shoulder" + side), ("shoulder" + side, "elbow" + side),
              ("elbow" + side, "wrist" + side), ("wrist" + side, "hand" + side), ("hand" + side, "finger" + side)]

names = list(J)
mesh = bpy.data.meshes.new("WraithSkeleton")
mesh.from_pydata([J[n][0] for n in names], [(names.index(a), names.index(b)) for a, b in BONES], [])
body = bpy.data.objects.new("SM_Wraith", mesh)
bpy.context.collection.objects.link(body)
bpy.context.view_layer.objects.active = body
body.select_set(True)
skin = body.modifiers.new("skin", "SKIN")
for i, n in enumerate(names):
    v = mesh.skin_vertices[0].data[i]
    v.radius = (J[n][1], J[n][2])
    v.use_root = n == "pelvis"
body.modifiers.new("sub", "SUBSURF").levels = 2
for m in list(body.modifiers):
    bpy.ops.object.modifier_apply(modifier=m.name)

# Wasted, uneven surface: a little noise along the normals.
tex = bpy.data.textures.new("WraithNoise", "CLOUDS")
tex.noise_scale = 0.06
disp = body.modifiers.new("disp", "DISPLACE")
disp.texture = tex
disp.strength = 0.012
disp.mid_level = 0.5
bpy.ops.object.modifier_apply(modifier=disp.name)
body.data.materials.append(material("Flesh"))
bpy.ops.object.shade_smooth()

for s in (1, -1):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=0.016, location=(0.268, 0.034 * s, 2.19))
    eye = bpy.context.active_object
    eye.data.materials.append(material("Eye"))

bpy.ops.object.select_all(action="SELECT")
bpy.context.view_layer.objects.active = body
bpy.ops.object.join()
body = bpy.context.active_object
body.name = "SM_Wraith"
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.02)
bpy.ops.object.mode_set(mode="OBJECT")
dims = body.dimensions
print("HSII Blender: wraith %d verts, %.2f x %.2f x %.2f m" % (len(body.data.vertices), dims.x, dims.y, dims.z))
path = os.path.join(OUT, "SM_Wraith.fbx")
bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                         axis_forward="X", axis_up="Z", mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False)
print("HSII Blender: exported", path)
