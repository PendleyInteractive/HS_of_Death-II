"""List the images each material in a .blend/.fbx/.obj uses, and whether the files resolve.

D:\\blender.exe --background --factory-startup --python Tools/blender/rh_images.py -- <file>
"""
import os
import sys

import bpy

path = sys.argv[sys.argv.index("--") + 1]
ext = os.path.splitext(path)[1].lower()
if ext == ".blend":
    bpy.ops.wm.open_mainfile(filepath=path)
elif ext == ".fbx":
    bpy.ops.import_scene.fbx(filepath=path)
else:
    bpy.ops.wm.obj_import(filepath=path)
for m in bpy.data.materials:
    if not m.use_nodes:
        print("RHM %s: no nodes" % m.name)
        continue
    imgs = []
    for n in m.node_tree.nodes:
        if n.type == "TEX_IMAGE" and n.image:
            im = n.image
            p = bpy.path.abspath(im.filepath)
            links = [l.to_socket.name for l in n.outputs[0].links]
            imgs.append("%s[%s]%s%s" % (os.path.basename(p), ",".join(links), "" if (im.packed_file or os.path.exists(p)) else " MISSING", " packed" if im.packed_file else ""))
    print("RHM %s: %s" % (m.name, " ; ".join(imgs) or "-"))
