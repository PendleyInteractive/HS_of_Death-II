"""Clean Tony Flanagan's free "Zombie Number 10 - Animated" (Fab, CC BY 4.0, see CREDITS.md) for Unreal:
drop the stray Icosphere helper, keep the rig and all 13 actions, cap textures at 1024.
Run: blender -b --python Tools/blender/zombie_prep.py
Writes Unreal/Saved/Creatures/Zombie10.glb."""
import bpy, os
from mathutils import Vector

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SRC = os.path.join(ROOT, "LocalSources", "Fab", "Zombie10", "extracted", "source", "zom_10.glb")
OUT = os.path.join(ROOT, "Unreal", "Saved", "Creatures")

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
for o in list(bpy.data.objects):
    if o.type == "MESH" and o.name.startswith("Icosphere"):
        bpy.data.objects.remove(o)
for a in list(bpy.data.actions):
    if a.name == "T Pose":
        bpy.data.actions.remove(a)
# One skinned mesh (body, trousers, eyes, lashes, hair) so Unreal makes a single skeletal mesh.
parts = [o for o in bpy.data.objects if o.type == "MESH"]
bpy.ops.object.select_all(action="DESELECT")
for o in parts:
    o.select_set(True)
body = next(o for o in parts if o.name == "Body")
bpy.context.view_layer.objects.active = body
bpy.ops.object.join()


def curves(action):
    if hasattr(action, "fcurves"):
        yield from action.fcurves
        return
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                yield from bag.fcurves


# The walk and run clips carry the hips forward (root motion baked into the hips). The game moves the
# actor itself, so take out each clip's straight-line travel and leave the stride in place.
for a in bpy.data.actions:
    if a.name not in ("Walk", "Run", "Running_Crawl", "Crawl"):
        continue
    for fc in curves(a):
        if "Hips" in fc.data_path and fc.data_path.endswith("location") and fc.array_index in (0, 2):
            k = fc.keyframe_points
            t0, t1, v0, v1 = k[0].co[0], k[-1].co[0], k[0].co[1], k[-1].co[1]
            for p in k:
                d = (v1 - v0) * (p.co[0] - t0) / max(t1 - t0, 1e-6)
                p.co[1] -= d
                p.handle_left[1] -= d
                p.handle_right[1] -= d
            print("ZOMBIE in place: %s axis %d removed %.1f" % (a.name, fc.array_index, v1 - v0))
# The rig is scaled 0.01 over a centimetre mesh; Unreal's glTF import drops that node scale and the
# zombie arrives 100 times too small. Bake the scale into the rig and mesh, and shrink the bone
# translations in every clip to match.
rig = next(o for o in bpy.data.objects if o.type == "ARMATURE")
k = rig.scale.x
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
body.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
# The mesh also hides a Y-up to Z-up turn in its parent-inverse matrix, which Unreal drops too (it arrived
# lying down). Put the vertices in the rig's own space and leave the mesh node with no transform.
body.data.transform(body.matrix_parent_inverse @ body.matrix_basis)
body.matrix_parent_inverse.identity()
body.matrix_basis.identity()
for a in bpy.data.actions:
    for fc in curves(a):
        if fc.data_path.endswith("location"):
            for p in fc.keyframe_points:
                p.co[1] *= k
                p.handle_left[1] *= k
                p.handle_right[1] *= k
print("ZOMBIE baked rig scale %.3f" % k)
for im in bpy.data.images:
    w, h = im.size
    if max(w, h) > 1024:
        f = 1024 / max(w, h)
        im.scale(max(1, int(w * f)), max(1, int(h * f)))
lo = Vector((1e9,) * 3); hi = Vector((-1e9,) * 3)
for o in bpy.data.objects:
    if o.type == "MESH":
        for c in o.bound_box:
            w = o.matrix_world @ Vector(c); lo = Vector(map(min, lo, w)); hi = Vector(map(max, hi, w))
print("ZOMBIE size=(%.3f %.3f %.3f) lo_z=%.3f actions=%s" % (*(hi - lo), lo.z, sorted(a.name for a in bpy.data.actions)))
os.makedirs(OUT, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, "Zombie10.glb"), export_format="GLB",
                          export_animation_mode="ACTIONS", export_image_format="AUTO", export_yup=True)
