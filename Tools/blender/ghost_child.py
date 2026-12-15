"""Bake NoEdge's free "Realistic 3D Child Character" (Fab, Standard License, see CREDITS.md) into still,
posed static meshes for the pale boy, the game's main apparition.
Run: blender -b --python Tools/blender/ghost_child.py -- [still|lunge]
  still (default): arms at the sides, head bowed -> RH_GhostChild (glimpses, the peeker, the corner figure)
  lunge: leaning in, arms reaching, head up and cocked, eyes black -> RH_GhostChildLunge (jump scares)
Writes Unreal/Saved/RenderHub/<name>.glb and preview PNGs, like rh_props.py."""
import bpy, os, math, sys
from mathutils import Matrix, Vector

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SRC = os.path.join(ROOT, "LocalSources", "Fab", "ChildNoEdge", "extracted", "fbx", "fbx Clean.fbx")
OUT = os.path.join(ROOT, "Unreal", "Saved", "RenderHub")
POSE = (sys.argv[sys.argv.index("--") + 1:] or ["still"])[0] if "--" in sys.argv else "still"
NAME = {"still": "RH_GhostChild", "lunge": "RH_GhostChildLunge"}[POSE]
DROP = ("Teeth", "Tongue", "TearLine", "EyeOcclusion")  # never seen, and they cost triangles

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="POSE")


def turn(bone, axis, degrees):
    """Rotate a pose bone about an armature-space axis through its head."""
    pb = arm.pose.bones[bone]
    h = pb.head.copy()
    r = Matrix.Translation(h) @ Matrix.Rotation(math.radians(degrees), 4, axis) @ Matrix.Translation(-h)
    pb.matrix = r @ pb.matrix
    bpy.context.view_layer.update()


# Rig space: X is the child's left, Y is up, Z is forward (the toes point +Z).
if POSE == "still":
    turn("L_Upperarm", "Z", -82)
    turn("R_Upperarm", "Z", 82)
    turn("L_Forearm", "X", 8)
    turn("R_Forearm", "X", 8)
    turn("Spine02", "X", 6)
    turn("Head", "X", 24)  # looking at the floor
    turn("Head", "Z", -6)  # and slightly aside
else:
    # Arms swung from the T-pose to reach forward at the player, a little low and uneven.
    turn("L_Upperarm", "Y", -86)
    turn("R_Upperarm", "Y", 82)
    turn("L_Upperarm", "Z", -8)
    turn("R_Upperarm", "Z", 4)
    turn("L_Forearm", "X", -14)
    turn("R_Forearm", "X", -26)
    turn("Waist", "X", 16)    # leaning in hard
    turn("Spine02", "X", 16)
    turn("Head", "X", -42)    # head snapped up to meet your eyes
    turn("Head", "Z", 28)     # cocked to one side
toe = arm.matrix_world.to_3x3() @ (arm.pose.bones["L_Foot"].tail - arm.pose.bones["L_Foot"].head)
bpy.ops.object.mode_set(mode="OBJECT")

meshes = []
for o in list(bpy.data.objects):
    if o.type != "MESH":
        continue
    if any(k in o.name for k in DROP):
        bpy.data.objects.remove(o)
        continue
    bpy.context.view_layer.objects.active = o
    if o.data.shape_keys:
        o.shape_key_clear()  # facial morphs: the face is held still
    for m in list(o.modifiers):
        if m.type == "ARMATURE":
            bpy.ops.object.modifier_apply(modifier=m.name)
    meshes.append(o)
for o in meshes:  # keep the rig's cm-to-m scale and Y-up rotation before the rig goes
    mw = o.matrix_world.copy()
    o.parent = None
    o.matrix_world = mw
bpy.data.objects.remove(arm)

bpy.ops.object.select_all(action="DESELECT")
for o in meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = meshes[0]
bpy.ops.object.join()
o = bpy.context.view_layer.objects.active
bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

# Face +X (the game's prop convention), then origin on the floor at the footprint centre.
facing = math.atan2(toe.y, toe.x)
o.data.transform(Matrix.Rotation(-facing, 4, "Z"))
vs = [v.co for v in o.data.vertices]
lo = Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
hi = Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
o.data.transform(Matrix.Translation(-Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))))
hi, lo = hi - lo, Vector((0, 0, 0))

# Pale and drained: every surface the same washed grey-blue, slightly rough; hair a little darker.
for slot in o.material_slots:
    m = slot.material
    if not m or not m.use_nodes:
        continue
    for n in m.node_tree.nodes:
        if n.type == "BSDF_PRINCIPLED":
            base = n.inputs["Base Color"]
            for link in list(base.links):
                m.node_tree.links.remove(link)
            dark = "hair" in m.name.lower() or "scalp" in m.name.lower()
            hollow = POSE == "lunge" and ("eye" in m.name.lower() or "cornea" in m.name.lower())
            base.default_value = (0.005, 0.005, 0.005, 1) if hollow else (0.16, 0.17, 0.19, 1) if dark else (0.62, 0.66, 0.70, 1)
            n.inputs["Roughness"].default_value = 0.8
            for link in list(n.inputs["Roughness"].links):
                m.node_tree.links.remove(link)
for im in bpy.data.images:
    w, h = im.size
    if max(w, h) > 1024:
        f = 1024 / max(w, h)
        im.scale(max(1, int(w * f)), max(1, int(h * f)))

tris = sum(len(p.vertices) - 2 for p in o.data.polygons)
print("GHOST size=(%.3f %.3f %.3f) tris=%d mats=%d facing=%.1f" % (*(hi - lo), tris, len(o.material_slots), math.degrees(facing)))
os.makedirs(OUT, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, NAME + ".glb"), export_format="GLB", export_apply=True,
                          export_image_format="AUTO", export_yup=True)

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "MATERIAL"
scene.render.resolution_x = scene.render.resolution_y = 512
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
cam.data.type = "ORTHO"
cam.data.ortho_scale = max(hi) * 1.2
scene.collection.objects.link(cam)
scene.camera = cam
centre = (lo + hi) / 2
centre.x = centre.y = 0
for view, d in (("front", Vector((1, 0, 0.1))), ("side", Vector((0, -1, 0.1)))):
    d.normalize()
    cam.location = centre + d * 6
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(OUT, "preview_%s_%s.png" % (NAME, view))
    bpy.ops.render.render(write_still=True)
