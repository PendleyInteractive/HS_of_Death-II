"""Normalize the downloaded RenderHub models (see CREDITS.md) for the game and export one GLB each.

D:\\blender.exe --background --factory-startup --python Tools/blender/rh_props.py -- <out_dir> [names...]

Game convention (same as flat_props.py): metres, origin on the floor at the centre of the footprint,
front facing +X. Imported materials are kept (the game does not repaint RH_ meshes).
Each export also renders previews from the front (+X) and three-quarter view to check orientation.
"""
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
RH = os.path.join(ROOT, "LocalSources", "RenderHub")
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = ARGS[0] if ARGS else os.path.join(ROOT, "Unreal", "Saved", "RenderHub")
ONLY = set(ARGS[1:])
os.makedirs(OUT, exist_ok=True)
MAX_TEX = 1024

TV = os.path.join(RH, "Flat", "OldTVSetType1", "extracted", "For renderhub old tv nr1", "Old TV Set nr 1.blend")
PHONE = os.path.join(RH, "Flat", "OldTelephoneX1", "extracted", "208_oldFonX1", "oldFonX1.fbx")
CHAIR = os.path.join(RH, "Flat", "PropsOldDirtyChair", "extracted", "Meshy_AI_Weathered_Solitude_20261029_texture_obj",
                     "Meshy_AI_Weathered_Solitude_20261029_texture.obj")
PIPES = os.path.join(RH, "Shop", "IndustrialPipesAssetPack", "extracted", "Industrial_Pipes_All_Files", "Industrial_Pipes_Blend",
                     "Industrial_Pipes.blend")

# name: source, objects to keep (None = all meshes), yaw in degrees (applied about Z so the front faces +X),
# extra rotation (euler degrees, before yaw), target size (axis, metres), origin ("floor" or "centre").
# base: put the prop on a box (depth, width, height in metres) with that material. A material named
# Game<Finish> (GameWood, GameDarkWood) is repainted by the game with its own finish; any other name is kept.
FAB = os.path.join(ROOT, "LocalSources", "Fab")
FURN = os.path.join(FAB, "OldFurniturePack", "extracted", "OldFurniturePack_01.blend")
MANSION = os.path.join(FAB, "OldHorrorMansionHall", "extracted", "Old Horror Mansion Hall GLB", "Old Horror Mansion Hall GLB.glb")

# RH_ is the prefix for every third-party model listed in CREDITS.md, not only RenderHub ones.
PROPS = {
    "RH_TV": dict(src=TV, keep=["ob.*", "ob. *"], rot=(0, 0, 0), yaw=90, size=("y", 0.72), origin="floor",
                  base=((0.46, 0.95, 0.5), "Mat_casing")),
    # Both face -Y in their sources (keypad / seat front), so a quarter turn faces them to +X.
    "RH_Telephone": dict(src=PHONE, keep=None, rot=(0, 0, 0), yaw=90, size=("y", 0.24), origin="floor"),
    "RH_PhoneTable": dict(src=PHONE, keep=None, rot=(0, 0, 0), yaw=90, size=("y", 0.24), origin="floor",
                          base=((0.36, 0.7, 0.8), "GameWood"), legs=True),
    "RH_KitchenChair": dict(src=CHAIR, keep=None, rot=(0, 0, 0), yaw=90, size=("z", 0.95), origin="floor"),
    # The straight pipe lies along Y in the pack; stand it up along Z.
    "RH_PipeStraight": dict(src=PIPES, keep=["Long_Pipe_Straight"], rot=(90, 0, 0), yaw=0, size=None, origin="floor"),
    "RH_PipeValve": dict(src=PIPES, keep=["Pipe_With_Valve_01"], rot=(0, 0, 0), yaw=0, size=None, origin="centre"),
    "RH_PipeGauge": dict(src=PIPES, keep=["Pipe_Pressure_Guage_Red"], rot=(0, 0, 0), yaw=0, size=None, origin="centre"),
    # Old Furniture Pack (BB Arts, CC-BY). Seats and shelves face -Y in the source, hence yaw 90.
    "RH_Couch": dict(src=FURN, keep=["Couch"], rot=(0, 0, 0), yaw=90, size=("y", 2.1), origin="floor"),
    "RH_DiningTable": dict(src=FURN, keep=["Table_01"], rot=(0, 0, 0), yaw=0, size=("z", 0.76), origin="floor"),
    "RH_DiningChair": dict(src=FURN, keep=["Chair_01"], rot=(0, 0, 0), yaw=90, size=("z", 0.95), origin="floor"),
    "RH_Bookcase": dict(src=FURN, keep=["WoodenShelf_03"], rot=(0, 0, 0), yaw=90, size=None, origin="floor"),
    "RH_Rug": dict(src=FURN, keep=["Carpet_01"], rot=(0, 0, 0), yaw=0, size=None, origin="floor"),
    # Abandoned Old Horror Mansion Hotel (karaman, Fab Standard License).
    "RH_Armchair": dict(src=MANSION, keep=["chair2"], rot=(0, 0, 0), yaw=90, size=("z", 1.15), origin="floor"),
    "RH_Chandelier": dict(src=MANSION, keep=["lantern_chandelier_01_4k"], rot=(0, 0, 0), yaw=0, size=None, origin="top"),
}


def load(src):
    ext = os.path.splitext(src)[1].lower()
    if ext == ".blend":
        bpy.ops.wm.open_mainfile(filepath=src)
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        if ext == ".fbx":
            bpy.ops.import_scene.fbx(filepath=src)
        elif ext in (".glb", ".gltf"):
            bpy.ops.import_scene.gltf(filepath=src)
        else:
            bpy.ops.wm.obj_import(filepath=src)


def bounds(objs):
    """World-space bounds from the vertices (bound_box is cached and goes stale after data.transform)."""
    pts = [o.matrix_world @ v.co for o in objs for v in o.data.vertices]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return lo, hi


def wanted(o, keep):
    if o.type != "MESH":
        return False
    if keep is None:
        return True
    return any(o.name == k or (k.endswith("*") and o.name.startswith(k[:-1])) for k in keep)


def build(name, cfg):
    load(cfg["src"])
    scene = bpy.context.scene
    depsgraph = bpy.context.evaluated_depsgraph_get()
    sources = [o for o in scene.objects if wanted(o, cfg["keep"])]
    if not sources:
        raise RuntimeError("%s: no meshes found" % name)
    # Fresh, visible, single-user copies with modifiers applied and world transforms baked in.
    parts = []
    for o in sources:
        me = bpy.data.meshes.new_from_object(o.evaluated_get(depsgraph), preserve_all_data_layers=True, depsgraph=depsgraph)
        me.transform(o.matrix_world)
        p = bpy.data.objects.new(o.name + "_rh", me)
        scene.collection.objects.link(p)
        parts.append(p)
    for o in list(scene.objects):
        if o not in parts:
            bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    if len(parts) > 1:
        bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    if len(scene.objects) != 1:
        raise RuntimeError("%s: join left %d objects" % (name, len(scene.objects)))
    o.name = name
    o.data.name = name
    rx, ry, rz = (math.radians(a) for a in cfg["rot"])
    o.data.transform(Matrix.Rotation(rz, 4, "Z") @ Matrix.Rotation(ry, 4, "Y") @ Matrix.Rotation(rx, 4, "X"))
    o.data.transform(Matrix.Rotation(math.radians(cfg["yaw"]), 4, "Z"))
    lo, hi = bounds([o])
    if cfg["size"]:
        axis, metres = cfg["size"]
        i = "xyz".index(axis)
        s = metres / (hi[i] - lo[i])
        o.data.transform(Matrix.Scale(s, 4))
        lo, hi = bounds([o])
    c = (lo + hi) / 2
    z = {"floor": lo.z, "top": hi.z}.get(cfg["origin"], c.z)
    shift = Vector((-c.x, -c.y, -z))
    o.data.transform(Matrix.Translation(shift))
    o.matrix_world = Matrix.Identity(4)
    if cfg.get("base"):
        (bd, bw, bh), mat_name = cfg["base"]
        o.data.transform(Matrix.Translation((0, 0, bh)))
        mat = bpy.data.materials.get(mat_name) or bpy.data.materials.new(mat_name)
        if mat.name not in [s.material.name for s in o.material_slots if s.material]:
            o.data.materials.append(mat)
        idx = [s.material.name if s.material else "" for s in o.material_slots].index(mat.name)
        if cfg.get("legs"):
            # A hall table: 3 cm top, four 3 cm legs and a low shelf, like the Blender SM_Landline table.
            boxes = [((bd, bw, 0.03), (0, 0, bh - 0.015)), ((bd - 0.04, bw - 0.06, 0.02), (0, 0, 0.25))]
            boxes += [((0.03, 0.03, bh - 0.03), (x * (bd / 2 - 0.03), y * (bw / 2 - 0.04), (bh - 0.03) / 2))
                      for x in (-1, 1) for y in (-1, 1)]
        else:
            boxes = [((bd, bw, bh), (0, 0, bh / 2))]
        pieces = []
        for size, loc in boxes:
            bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
            p = bpy.context.active_object
            p.scale = size
            bpy.ops.object.transform_apply(scale=True)
            pieces.append(p)
        bpy.ops.object.select_all(action="DESELECT")
        for p in pieces:
            p.select_set(True)
        bpy.context.view_layer.objects.active = pieces[0]
        if len(pieces) > 1:
            bpy.ops.object.join()
        b = bpy.context.view_layer.objects.active
        b.data.materials.clear()
        for s in o.material_slots:
            b.data.materials.append(s.material)
        for poly in b.data.polygons:
            poly.material_index = idx
        bpy.ops.object.select_all(action="DESELECT")
        b.select_set(True)
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.join()
    lo, hi = bounds([o])
    # A TV that is switched off: keep the screen's colour but drop its glow (the game lights it).
    for slot in o.material_slots:
        m = slot.material
        if m and m.use_nodes:
            for n in m.node_tree.nodes:
                if n.type == "BSDF_PRINCIPLED" and name.startswith("RH_TV"):
                    n.inputs["Emission Strength"].default_value = 0.0
                if n.type == "EMISSION" and name.startswith("RH_TV"):
                    n.inputs["Strength"].default_value = 0.0
    # Props are seen at arm's length at most: cap textures at MAX_TEX (the TV's source is 8000 px).
    for im in bpy.data.images:
        w, h = im.size
        if max(w, h) > MAX_TEX:
            f = MAX_TEX / max(w, h)
            im.scale(max(1, int(w * f)), max(1, int(h * f)))
    print("RHP %s size=(%.3f %.3f %.3f) verts=%d mats=%d" % (name, *(hi - lo), len(o.data.vertices), len(o.material_slots)))
    path = os.path.join(OUT, name + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=False, export_apply=True,
                              export_image_format="AUTO", export_yup=True)
    print("RHP exported", path)
    preview(name, o, lo, hi)


def preview(name, o, lo, hi):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x = scene.render.resolution_y = 512
    scene.render.film_transparent = False
    size = max(hi - lo)
    centre = (lo + hi) / 2
    cam_data = bpy.data.cameras.new("rh_cam")
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = size * 1.25
    cam = bpy.data.objects.new("rh_cam", cam_data)
    scene.collection.objects.link(cam)
    scene.camera = cam
    for view, direction in (("front", Vector((1, 0, 0.15))), ("quarter", Vector((1, -1, 0.6)))):
        d = direction.normalized()
        cam.location = centre + d * size * 3
        cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(OUT, "preview_%s_%s.png" % (name, view))
        bpy.ops.render.render(write_still=True)


for name, cfg in PROPS.items():
    if ONLY and name not in ONLY:
        continue
    build(name, cfg)
