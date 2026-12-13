"""Render a contact sheet of exported FBX props (Workbench), to check the modelling.
D:\\blender.exe --background --factory-startup --python Tools/blender/preview.py -- <fbx_dir> <out.png>
"""
import glob
import math
import os
import sys

import bpy

args = sys.argv[sys.argv.index("--") + 1:]
src, out = args[0], args[1]
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete()
files = sorted(glob.glob(os.path.join(src, "*.fbx")))
cols = 5
for i, f in enumerate(files):
    bpy.ops.import_scene.fbx(filepath=f)
    for o in bpy.context.selected_objects:
        o.location = ((i % cols) * 3.0, -(i // cols) * 3.0, 0)
        o.rotation_euler[2] += math.radians(-35)
scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "MATERIAL"
scene.display.shading.show_cavity = True
scene.display.shading.show_shadows = True
scene.render.resolution_x, scene.render.resolution_y = 1600, 1000
cam = bpy.data.cameras.new("cam")
cam.type = "ORTHO"
cam.ortho_scale = 16
co = bpy.data.objects.new("cam", cam)
scene.collection.objects.link(co)
co.location = (6, -14, 11)
co.rotation_euler = (math.radians(58), 0, math.radians(0))
scene.camera = co
colors = {"Wood": (.45, .28, .15, 1), "DarkWood": (.2, .12, .07, 1), "Fabric": (.25, .3, .4, 1), "Linen": (.85, .82, .75, 1),
          "Metal": (.5, .52, .55, 1), "Paint": (.8, .78, .72, 1), "Glass": (.5, .7, .8, 1), "Screen": (.05, .07, .1, 1), "Ceramic": (.9, .9, .88, 1)}
for m in bpy.data.materials:
    key = m.name.split(".")[0]
    if key in colors:
        m.diffuse_color = colors[key]
scene.render.filepath = out
bpy.ops.render.render(write_still=True)
print("HSII preview:", out)
