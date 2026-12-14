"""Normalise Poly Haven CC0 furniture (https://polyhaven.com, glTF 2K) to the game's prop convention.

The game's props (flat_props.py, house_props.py) are metres, origin on the floor at the footprint centre,
front facing +X. Poly Haven models face -Y at real-world scale. Each model is turned to face +X, its origin
moved to the floor centre, kept at real scale unless it overruns the prop it replaces (then scaled down
uniformly), and exported as a GLB with its scanned PBR textures embedded. A preview PNG is rendered per prop.

Run headless:
  D:\\blender.exe --background --factory-startup --python Tools/blender/polyhaven_props.py -- <download dir> <out dir> [SM_A,SM_B]
(the optional third argument rebuilds only the named props; SM_TableLamp, SM_Curtains and SM_Cornice are modelled here)
"""
import math
import os
import sys

import bpy
from mathutils import Vector

ARGS = sys.argv[sys.argv.index("--") + 1:]
SRC, OUT = ARGS[0], ARGS[1]
os.makedirs(OUT, exist_ok=True)

# Game prop name -> (Poly Haven asset, largest footprint (depth X, width Y, height Z) in metres, extra yaw degrees).
# Footprints come from the props they replace; new props get room-sized limits.
PROPS = {
    "SM_Sofa": ("sofa_03", (1.0, 2.2, 1.0), 0),
    "SM_Bed": ("old_bed_frame", (2.2, 1.6, 1.4), 0),
    "SM_Chair": ("dining_chair_02", (0.6, 0.6, 1.1), 0),
    "SM_Nightstand": ("painted_wooden_nightstand", (0.6, 0.6, 0.8), 0),
    "SM_Cabinet": ("drawer_cabinet", (0.6, 1.3, 2.0), 0),
    "SM_GrandfatherClock": ("vintage_grandfather_clock_01", (0.6, 0.7, 2.3), 0),
    "SM_RockingChair": ("Rockingchair_01", (1.2, 0.8, 1.2), 0),
    "SM_SideTable": ("side_table_01", (0.6, 0.6, 0.8), 0),
    "SM_OilLamp": ("vintage_oil_lamp", (0.3, 0.3, 0.9), 0),
    "SM_WallClock": ("wall_clock", (0.15, 0.5, 0.5), 0),
    # Second set: the rest of the modelled furniture, and the clutter that makes rooms lived in.
    "SM_Table": ("wooden_table_02", (0.8, 1.2, 0.76), 0),
    "SM_Desk": ("WoodenTable_03", (0.6, 1.3, 0.76), 0),
    "SM_CoffeeTable": ("CoffeeTable_01", (0.8, 1.3, 0.5), 0),
    "SM_TVConsole": ("ClassicConsole_01", (0.5, 1.5, 0.8), 0),
    "SM_CRT": ("Television_01", (0.5, 0.62, 0.5), 0),
    "SM_ArmChair": ("ArmChair_01", (1.0, 1.0, 1.2), 0),
    "SM_Dresser": ("painted_wooden_cabinet", (0.65, 1.25, 1.2), 0),
    "SM_Shelf": ("Shelf_01", (0.3, 1.0, 2.1), 0),
    "SM_Bookshelf": ("Shelf_01", (0.3, 0.95, 1.95), 0),  # filled with the scanned book sets (fill_books)
    "SM_Crate": ("cardboard_box_01", (0.62, 0.62, 0.8), 0),  # two boxes stacked, the old crate's footprint
    "SM_CrateWood": ("wooden_crate_02", (1.2, 1.2, 1.0), 0),
    "SM_Box": ("cardboard_box_01", (1, 1, 1), 0),
    "SM_SteelShelf": ("steel_frame_shelves_01", (0.6, 1.3, 2.2), 0),
    "SM_Mirror": ("ornate_mirror_01", (0.6, 1.0, 2.0), 0),
    "SM_DeskLamp": ("desk_lamp_arm_01", (1, 1, 1), 0),
    "SM_Ladder": ("wooden_ladder", (0.8, 1.0, 2.4), 0),
    "SM_Microwave": ("vintage_microwave", (0.4, 0.55, 0.32), 0),  # the scan is about twice real size
}
for _name, _asset in (("SM_Books", "book_encyclopedia_set_01"), ("SM_Frame1", "hanging_picture_frame_01"),
                      ("SM_Frame2", "hanging_picture_frame_02"), ("SM_Frame3", "hanging_picture_frame_03"),
                      ("SM_FrameFancy", "fancy_picture_frame_01"), ("SM_PhotoStand1", "standing_picture_frame_01"),
                      ("SM_PhotoStand2", "standing_picture_frame_02"), ("SM_Plant1", "potted_plant_01"),
                      ("SM_Plant2", "potted_plant_02"), ("SM_Plant4", "potted_plant_04"), ("SM_Vase", "ceramic_vase_01"),
                      ("SM_Pillows", "throw_pillows_01"), ("SM_TeaSet", "tea_set_01"), ("SM_Wine", "wine_bottles_01"),
                      ("SM_AlarmClock", "alarm_clock_01"), ("SM_MantelClock", "mantel_clock_01"),
                      ("SM_Notepads", "office_notepads"), ("SM_Binder", "binder_notebook"), ("SM_TrashBag", "trashbag"),
                      ("SM_Basket", "wicker_basket_01"), ("SM_Suitcase", "vintage_suitcase"), ("SM_Duck", "rubber_duck_toy"),
                      ("SM_Ukulele", "Ukulele_01"), ("SM_Football", "football"), ("SM_Kettle", "vintage_electric_kettle"),
                      ("SM_Pot", "pot_enamel_01"), ("SM_Board", "wooden_cutting_board"),
                      ("SM_Jug", "jug_01"), ("SM_Apple", "food_apple_01"), ("SM_Bananas", "bananas"),
                      ("SM_Bleach", "bleach_bottle"), ("SM_Cleaner", "multi_cleaner_bottle"), ("SM_Plunger", "plunger"),
                      ("SM_SprayPaint", "spray_paint_bottles"), ("SM_Toolbox", "metal_toolbox"), ("SM_Tyre", "old_tyre")):
    PROPS[_name] = (_asset, (3, 3, 3), 0)  # small things: always real size
# Left out: dining_table, vintage_cabinet_01, wooden_bookshelf_worn, painted_wooden_table, vintage_wooden_drawer_01,
# coffee_table_round_01 and television_02 only fit their slots below 80% of real size (or would move the TV event's
# screen), so the original props stay there.


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def bounds(objs):
    lo = Vector((1e9, 1e9, 1e9))
    hi = Vector((-1e9, -1e9, -1e9))
    for o in objs:
        for c in o.bound_box:
            w = o.matrix_world @ Vector(c)
            lo = Vector(map(min, lo, w))
            hi = Vector(map(max, hi, w))
    return lo, hi


def preview(path, size):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x, scene.render.resolution_y = 480, 360
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    d = max(size) * 2.2
    # Three-quarter view from the front (+X) and the right (-Y), slightly above.
    cam.location = (d, -d * 0.6, size[2] * 0.9 + d * 0.35)
    target = Vector((0, 0, size[2] * 0.45))
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(cam)


def textured(name, stem, tint=(1, 1, 1)):
    """A material from a Poly Haven texture set (diffuse, DirectX normal, roughness) in SRC/<stem>."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    def img(suffix, colour):
        n = nt.nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(os.path.join(SRC, stem, f"{stem}_{suffix}_2k.jpg"))
        if not colour:
            n.image.colorspace_settings.name = "Non-Color"
        return n
    diff = img("diff", True)
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type, mix.blend_type = "RGBA", "MULTIPLY"
    mix.inputs[0].default_value = 1.0
    nt.links.new(diff.outputs[0], mix.inputs[6])
    mix.inputs[7].default_value = (*tint, 1)
    nt.links.new(mix.outputs[2], bsdf.inputs["Base Color"])
    nt.links.new(img("rough", False).outputs[0], bsdf.inputs["Roughness"])
    nmap = nt.nodes.new("ShaderNodeNormalMap")
    nt.links.new(img("nor_dx", False).outputs[0], nmap.inputs["Color"])
    nt.links.new(nmap.outputs[0], bsdf.inputs["Normal"])
    return m


def dress_bed(obj, size):
    """Lay a mattress and a rumpled sheet on the iron bed's springs (found by a ray cast down the centre)."""
    depsgraph = bpy.context.evaluated_depsgraph_get()
    hit, loc, *_ = bpy.context.scene.ray_cast(depsgraph, Vector((0, 0, size.z + 1)), Vector((0, 0, -1)))
    springs = loc.z if hit else 0.42
    parts = []
    for label, dims, z, mat, cuts in (("mattress", (size.x * 0.9, size.y * 0.86, 0.16), springs + 0.08,
                                       textured("bed_mattress", "fabric_pattern_05", (0.75, 0.72, 0.66)), 2),
                                      ("sheet", (size.x * 0.62, size.y * 0.95, 0.05), springs + 0.18,
                                       textured("bed_sheet", "fabric_pattern_05", (0.5, 0.52, 0.55)), 6)):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(size.x * 0.12 if label == "sheet" else 0, 0, z))
        o = bpy.context.active_object
        o.name, o.scale = label, dims
        bpy.ops.object.transform_apply(scale=True)
        o.modifiers.new("bevel", "BEVEL").width = 0.04
        bpy.ops.object.modifier_apply(modifier="bevel")
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.subdivide(number_cuts=cuts)
        if label == "sheet":
            bpy.ops.transform.vertex_random(offset=0.025, seed=41)
        bpy.ops.object.mode_set(mode="OBJECT")
        bpy.ops.object.shade_smooth()
        bpy.ops.uv.smart_project() if False else None
        o.data.materials.append(mat)
        uv = o.data.uv_layers.new()
        for poly in o.data.polygons:
            for li in poly.loop_indices:
                v = o.data.vertices[o.data.loops[li].vertex_index].co
                uv.data[li].uv = (v.x / 0.8 + v.z, v.y / 0.8 + v.z)
        parts.append(o)
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts + [obj]:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.join()
    print(f"HSII_PH bed dressed: springs at {springs:.2f} m")


def fill_books(obj, size):
    """Stand copies of the scanned encyclopedia set on every board of the shelf unit that has room for them."""
    depsgraph = bpy.context.evaluated_depsgraph_get()
    boards, z = [], size.z + 0.5
    while z > 0.05:
        hit, loc, normal, *_ = bpy.context.scene.ray_cast(depsgraph, Vector((0, 0.05, z)), Vector((0, 0, -1)))
        if not hit:
            break
        if normal.z > 0.5:
            boards.append(loc.z)
        z = loc.z - 0.004
    folder = os.path.join(SRC, "book_encyclopedia_set_01")
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.gltf(filepath=os.path.join(folder, next(f for f in os.listdir(folder) if f.endswith(".gltf"))))
    parts = [o for o in bpy.context.scene.objects if o not in before]
    names = [o.name for o in parts]
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts:
        o.select_set(o.type == "MESH")
    meshes = [o for o in parts if o.type == "MESH"]
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.join()
    books = bpy.context.active_object
    for n in names:  # empties left by the import (joined meshes are gone already)
        if n != books.name and n in bpy.data.objects:
            bpy.data.objects.remove(bpy.data.objects[n])
    books.rotation_mode = "XYZ"
    books.rotation_euler = (0, 0, math.radians(90))
    bpy.ops.object.transform_apply(rotation=True)
    lo, hi = bounds([books])
    books.location = (-(lo.x + hi.x) / 2, -(lo.y + hi.y) / 2, -lo.z)
    bpy.ops.object.transform_apply(location=True)
    bsize = hi - lo
    placed = []
    for i, zb in enumerate(sorted(boards)):
        above = [b for b in boards if b > zb + 0.01]
        if not above:  # the top of the unit
            continue
        room = min(above) - zb
        if room < bsize.z + 0.02:
            continue
        b = books.copy()
        b.data = books.data
        bpy.context.scene.collection.objects.link(b)
        # Pushed to the back board, a little off centre, alternating sides.
        b.location = (-size.x / 2 + bsize.x / 2 + 0.025, (0.12 if i % 2 else -0.1), zb)
        b.rotation_euler = (0.0, 0.0, 0.0)
        placed.append(b)
    bpy.data.objects.remove(books)
    bpy.ops.object.select_all(action="DESELECT")
    for b in placed:
        b.select_set(True)
        b.data = b.data.copy()
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.join()
    print(f"HSII_PH bookshelf boards at {[round(b, 2) for b in sorted(boards)]}, {len(placed)} book sets")


def build(name, asset, limit, yaw):
    clear()
    folder = os.path.join(SRC, asset)
    gltf = next(f for f in os.listdir(folder) if f.endswith(".gltf"))
    bpy.ops.import_scene.gltf(filepath=os.path.join(folder, gltf))
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    # Bake every transform into the meshes, then join them into one object (materials stay as slots).
    for o in bpy.context.scene.objects:
        o.select_set(o.type == "MESH")
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.join()
    obj = bpy.context.active_object
    for o in list(bpy.context.scene.objects):
        if o is not obj:
            bpy.data.objects.remove(o)
    obj.name = name
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    obj.rotation_mode = "XYZ"  # glTF imports use quaternions; Euler is ignored otherwise
    obj.rotation_euler = (0, 0, math.radians(90 + yaw))  # -Y front -> +X front
    bpy.ops.object.transform_apply(rotation=True)
    lo, hi = bounds([obj])
    size = hi - lo
    fit = min(1.0, *(limit[i] / size[i] for i in range(3)))
    obj.location = (-(lo.x + hi.x) / 2, -(lo.y + hi.y) / 2, -lo.z)
    bpy.ops.object.transform_apply(location=True)
    if fit < 1.0:
        obj.scale = (fit, fit, fit)
        bpy.ops.object.transform_apply(scale=True)
    size = size * fit
    if name == "SM_Bed":
        dress_bed(obj, size)
    if name == "SM_Bookshelf":
        fill_books(obj, size)
    if name == "SM_Crate":
        # A second box on the first, turned a little: the stack the old crate prop was.
        top = obj.copy()
        top.data = obj.data.copy()
        bpy.context.scene.collection.objects.link(top)
        top.rotation_euler = (0, 0, math.radians(97))
        top.scale = (0.85, 0.85, 0.85)
        top.location = (0.02, 0.01, size.z)
        bpy.ops.object.select_all(action="DESELECT")
        top.select_set(True)
        bpy.context.view_layer.objects.active = top
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.join()
        lo, hi = bounds([obj])
        size = hi - lo
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name + ".glb"), export_format="GLB",
                              use_selection=False, export_apply=True)
    preview(os.path.join(OUT, name + ".png"), size)
    slots = [s.material.name for s in obj.material_slots if s.material]
    print(f"HSII_PH {name} {asset} size_m={size.x:.2f}x{size.y:.2f}x{size.z:.2f} fit={fit:.2f} slots={slots}")


def table_lamp():
    """A bedside or console lamp: glazed ceramic body, brass neck, fabric drum shade (slot "Shade",
    which the game swaps for a material that glows while the room's lights are on)."""
    clear()
    parts = []
    def add(op, mat, **kw):
        op(**kw)
        o = bpy.context.active_object
        o.data.materials.append(mat)
        parts.append(o)
        return o
    ceramic = textured("Ceramic", "white_plaster_rough_01", (0.62, 0.58, 0.5))
    ceramic.node_tree.nodes["Principled BSDF"].inputs["Coat Weight"].default_value = 0.8
    brass = bpy.data.materials.new("Metal_Brass")
    brass.use_nodes = True
    b = brass.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (0.55, 0.38, 0.16, 1)
    b.inputs["Metallic"].default_value = 1.0
    b.inputs["Roughness"].default_value = 0.35
    shade = bpy.data.materials.new("Shade")
    shade.use_nodes = True
    shade.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.85, 0.76, 0.6, 1)
    add(bpy.ops.mesh.primitive_cylinder_add, brass, radius=0.075, depth=0.02, location=(0, 0, 0.01), vertices=40)
    body = add(bpy.ops.mesh.primitive_uv_sphere_add, ceramic, radius=1, location=(0, 0, 0.15), segments=40, ring_count=20)
    body.scale = (0.095, 0.095, 0.13)
    add(bpy.ops.mesh.primitive_cylinder_add, brass, radius=0.012, depth=0.14, location=(0, 0, 0.33), vertices=16)
    drum = add(bpy.ops.mesh.primitive_cone_add, shade, radius1=0.2, radius2=0.13, depth=0.24,
               location=(0, 0, 0.46), vertices=48, end_fill_type="NOTHING")
    drum.modifiers.new("thick", "SOLIDIFY").thickness = 0.006
    for o in parts:
        bpy.ops.object.select_all(action="DESELECT")
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.transform_apply(scale=True)
        for m in o.modifiers:
            bpy.ops.object.modifier_apply(modifier=m.name)
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.smart_project(island_margin=0.02)
        bpy.ops.object.mode_set(mode="OBJECT")
        bpy.ops.object.shade_smooth()
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.join()
    obj = bpy.context.active_object
    obj.name = "SM_TableLamp"
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, "SM_TableLamp.glb"), export_format="GLB", export_apply=True)
    preview(os.path.join(OUT, "SM_TableLamp.png"), Vector((0.4, 0.4, 0.58)))
    print("HSII_PH SM_TableLamp procedural size_m=0.40x0.40x0.58")


def export_parts(name, parts, size):
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    bpy.context.active_object.name = name
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name + ".glb"), export_format="GLB", export_apply=True)
    preview(os.path.join(OUT, name + ".png"), size)
    print(f"HSII_PH {name} procedural size_m={size[0]:.2f}x{size[1]:.2f}x{size[2]:.2f}")


def grid_mesh(name, nu, nv, point, mat, thickness=0.0):
    """A (nu+1) x (nv+1) quad sheet; point(u, v) gives each vertex and its UV, u and v running 0..1."""
    import bmesh
    me = bpy.data.meshes.new(name)
    bm = bmesh.new()
    uvl = bm.loops.layers.uv.new()
    verts, uvs = [], []
    for j in range(nv + 1):
        for i in range(nu + 1):
            co, uv = point(i / nu, j / nv)
            verts.append(bm.verts.new(co))
            uvs.append(uv)
    for j in range(nv):
        for i in range(nu):
            ids = (j * (nu + 1) + i, j * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i)
            f = bm.faces.new([verts[k] for k in ids])
            for loop, k in zip(f.loops, ids):
                loop[uvl].uv = uvs[k]
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(mat)
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    if thickness:
        o.modifiers.new("thick", "SOLIDIFY").thickness = thickness
        bpy.ops.object.modifier_apply(modifier="thick")
    bpy.ops.object.shade_smooth()
    return o


def curtains():
    """Heavy pleated drapes either side of a window, on a dark wooden pole with turned finials.
    Origin at the window prop's origin (the game's SM_Window, scaled to 1.62 m wide); front +X, into the room.
    The drapes stop just under the sill so furniture below a window stays clear."""
    clear()
    # Plain deep-red velvet: a flat colour with the fabric's weave kept only in the normal and roughness maps.
    velvet = textured("Curtain", "fabric_pattern_05")
    vt = velvet.node_tree
    for link in list(vt.links):
        if link.to_node.name == "Principled BSDF" and link.to_socket.name == "Base Color":
            vt.links.remove(link)
    vb = vt.nodes["Principled BSDF"]
    vb.inputs["Base Color"].default_value = (0.12, 0.012, 0.016, 1)
    vb.inputs["Sheen Weight"].default_value = 0.25
    vb.inputs["Sheen Tint"].default_value = (0.6, 0.25, 0.25, 1)
    pole = bpy.data.materials.new("Pole")
    pole.use_nodes = True
    p = pole.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (0.08, 0.045, 0.025, 1)
    p.inputs["Roughness"].default_value = 0.4
    top, hem, width, centre = 2.0, 0.72, 0.46, 0.88
    parts = []
    for side in (-1, 1):
        def point(u, v, side=side):
            y = side * (centre - width / 2 + u * width)
            z = hem + v * (top - hem)
            # Pleats deepen and widen toward the hem; the drape swings out a little from the wall as it falls.
            depth = 0.028 + 0.022 * (1 - v)
            x = 0.12 + depth * math.sin(u * math.pi * 2 * 7) + 0.05 * (1 - v) ** 2 * (0.6 + 0.4 * u)
            # A gentle gather toward the window side at the hem.
            y -= side * 0.05 * (1 - v) ** 2 * u
            return (x, y, z), (u * width / 0.5 * 1.6, z / 0.5)
        parts.append(grid_mesh(f"drape{side}", 112, 40, point, velvet, 0.006))
    bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=0.016, depth=2.3, location=(0.12, 0, top + 0.03),
                                        rotation=(math.radians(90), 0, 0))
    parts.append(bpy.context.active_object)
    for y in (-1.17, 1.17):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=0.035, location=(0.12, y, top + 0.03))
        parts.append(bpy.context.active_object)
    for y in (-0.98, 0.98):  # brackets back to the wall
        bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.01, depth=0.14, location=(0.05, y, top + 0.03),
                                            rotation=(0, math.radians(90), 0))
        parts.append(bpy.context.active_object)
    for o in parts[2:]:
        o.data.materials.append(pole)
        bpy.ops.object.select_all(action="DESELECT")
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.shade_smooth()
    export_parts("SM_Curtains", parts, Vector((0.25, 2.4, top + 0.07)))


def cornice():
    """1 m of coved plaster cornice for the join of wall and ceiling. Centred on a 20 cm wall with a profile on both
    faces (the game lays one along every wall segment, stretched along Y); origin at the ceiling, hanging down."""
    import bmesh
    clear()
    half = 0.10
    prof = [(half - 0.001, -0.125), (half + 0.012, -0.122), (half + 0.018, -0.112), (half + 0.018, -0.104), (half + 0.024, -0.1)]
    cx, cz, r = half + 0.024 + 0.075, -0.1, 0.075  # concave cove, its centre out in the room
    for k in range(1, 13):
        a = math.radians(180 - k * 7.5)
        prof.append((cx + r * math.cos(a), cz + r * math.sin(a)))
    prof += [(cx + 0.012, -0.025), (cx + 0.012, -0.012), (cx + 0.02, -0.012), (cx + 0.02, 0.0)]
    section = [(-x, z) for x, z in reversed(prof)] + prof
    me = bpy.data.meshes.new("cornice")
    bm = bmesh.new()
    rings = []
    for y in (-0.5, 0.5):
        rings.append([bm.verts.new((x, y, z)) for x, z in section])
    n = len(section)
    for i in range(n - 1):
        bm.faces.new([rings[0][i], rings[0][i + 1], rings[1][i + 1], rings[1][i]])
    bm.faces.new([rings[0][n - 1], rings[0][0], rings[1][0], rings[1][n - 1]])  # the top, against the ceiling
    bm.faces.new(rings[0][::-1])
    bm.faces.new(rings[1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new("SM_Cornice", me)
    bpy.context.scene.collection.objects.link(o)
    paint = bpy.data.materials.new("Cornice")
    paint.use_nodes = True
    b = paint.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (0.78, 0.75, 0.69, 1)
    b.inputs["Roughness"].default_value = 0.6
    me.materials.append(paint)
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")
    export_parts("SM_Cornice", [o], Vector((2 * (cx + 0.02), 1.0, 0.125)))


ONLY = set(ARGS[2].split(",")) if len(ARGS) > 2 else None
if ONLY is None or "SM_Curtains" in ONLY:
    curtains()
if ONLY is None or "SM_Cornice" in ONLY:
    cornice()
for name, (asset, limit, yaw) in PROPS.items():
    if ONLY is None or name in ONLY:
        build(name, asset, limit, yaw)
if ONLY is None or "SM_TableLamp" in ONLY:
    table_lamp()
print("HSII_PH done")
