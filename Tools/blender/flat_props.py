"""Model the flat's furniture and fittings in Blender and export one FBX per prop.

Run headless:  D:\\blender.exe --background --factory-startup --python Tools/blender/flat_props.py -- <out_dir>

Units are metres in Blender (Unreal imports them as centimetres x100). Every prop has its
origin at floor level, centred, facing +X. Parts carry material slot names that the game maps
to its own finishes: Wood, DarkWood, Fabric, Linen, Metal, Paint, Glass, Screen, Ceramic.
"""
import math
import os
import sys

import bpy

OUT = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else os.path.join(os.getcwd(), "Saved", "Blender")
os.makedirs(OUT, exist_ok=True)

MATS = {}


def mat(name):
    if name not in MATS:
        MATS[name] = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    return MATS[name]


def clear():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()


def box(name, size, loc, material, bevel=0.01, segments=2):
    """A bevelled box. size and loc in metres; loc is the box centre."""
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.active_object
    o.name = name
    o.scale = size
    bpy.ops.object.transform_apply(scale=True)
    if bevel > 0:
        m = o.modifiers.new("bevel", "BEVEL")
        m.width = min(bevel, min(size) * 0.45)
        m.segments = segments
        m.limit_method = "ANGLE"
        bpy.ops.object.modifier_apply(modifier=m.name)
    o.data.materials.append(mat(material))
    return o


def cyl(name, radius, depth, loc, material, rot=(0, 0, 0), verts=24):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=radius, depth=depth, location=loc, rotation=rot)
    o = bpy.context.active_object
    o.name = name
    o.data.materials.append(mat(material))
    return o


def cushion(name, size, loc, material, puff=0.35):
    """A soft cushion: subdivided box, smoothed and slightly puffed."""
    o = box(name, size, loc, material, bevel=min(size) * 0.3, segments=4)
    m = o.modifiers.new("sub", "SUBSURF")
    m.levels = 2
    bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.ops.object.shade_smooth()
    return o


def finish(name):
    """Join everything in the scene into one object, UV it and export it."""
    objs = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    o = bpy.context.active_object
    o.name = name
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")
    path = os.path.join(OUT, name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="X", axis_up="Z", mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False)
    print("HSII Blender: exported", path)
    clear()


# ---------------------------------------------------------------- props
def door():
    # A four-panel interior door in its frame. 0.9 x 2.1 m, 4 cm thick, facing +X.
    box("leaf", (0.04, 0.84, 2.04), (0, 0, 1.02), "Paint", 0.004)
    for z in (0.55, 1.45):
        for y in (-0.2, 0.2):
            box("panel", (0.012, 0.3, 0.7 if z < 1 else 0.62), (0.022, y, z), "Paint", 0.006, 3)
    cyl("knob", 0.028, 0.06, (0.05, -0.34, 1.0), "Metal", rot=(0, math.pi / 2, 0))
    cyl("rose", 0.03, 0.01, (0.026, -0.34, 1.0), "Metal", rot=(0, math.pi / 2, 0))
    for y in (-0.455, 0.455):
        box("jamb", (0.12, 0.07, 2.12), (0, y, 1.06), "Paint", 0.006)
    box("head", (0.12, 0.98, 0.07), (0, 0, 2.115), "Paint", 0.006)
    finish("SM_Door")


def window():
    # Sash window with frame, glazing bars and sill. 1.2 x 1.3 m, set into a wall at sill height 0.9 m.
    w, h, z0 = 1.2, 1.3, 0.9
    box("sill", (0.2, w + 0.16, 0.05), (0.04, 0, z0 - 0.02), "Paint", 0.01)
    for y in (-w / 2, w / 2):
        box("side", (0.12, 0.06, h), (0, y, z0 + h / 2), "Paint", 0.006)
    for z in (z0, z0 + h / 2, z0 + h):
        box("rail", (0.12, w, 0.06), (0, 0, z), "Paint", 0.006)
    box("bar", (0.05, 0.03, h), (0, 0, z0 + h / 2), "Paint", 0.004)
    box("glass", (0.008, w - 0.04, h - 0.04), (-0.01, 0, z0 + h / 2), "Glass", 0)
    finish("SM_Window")


def bed():
    # Single bed: frame, mattress, duvet with a fold, two pillows, headboard.
    box("frame", (2.0, 0.95, 0.28), (0, 0, 0.2), "Wood", 0.02)
    for x in (-0.95, 0.95):
        for y in (-0.42, 0.42):
            box("leg", (0.06, 0.06, 0.08), (x, y, 0.04), "DarkWood", 0.005)
    box("headboard", (0.06, 0.98, 0.9), (-1.02, 0, 0.6), "Wood", 0.02)
    cushion("mattress", (1.94, 0.9, 0.2), (0, 0, 0.44), "Linen")
    cushion("duvet", (1.45, 0.98, 0.08), (0.24, 0, 0.56), "Fabric")
    cushion("fold", (0.22, 0.98, 0.1), (-0.42, 0, 0.6), "Linen")
    for y in (-0.2, 0.2):
        cushion("pillow", (0.38, 0.5, 0.14), (-0.78, y * 0.6, 0.62), "Linen")
    finish("SM_Bed")


def desk():
    box("top", (0.6, 1.3, 0.035), (0, 0, 0.74), "Wood", 0.008)
    for y in (-0.6, 0.6):
        box("side", (0.56, 0.035, 0.72), (0, y, 0.36), "Wood", 0.006)
    box("back", (0.02, 1.2, 0.35), (-0.27, 0, 0.55), "Wood", 0.004)
    box("drawers", (0.55, 0.4, 0.5), (0, 0.38, 0.45), "Wood", 0.008)
    for z in (0.33, 0.57):
        box("front", (0.02, 0.38, 0.22), (0.28, 0.38, z), "DarkWood", 0.006, 3)
        box("pull", (0.02, 0.1, 0.015), (0.3, 0.38, z + 0.06), "Metal", 0.004)
    # Laptop, closed, and a mug.
    box("laptop", (0.24, 0.33, 0.018), (0.02, -0.25, 0.768), "Metal", 0.006)
    cyl("mug", 0.04, 0.1, (0.12, 0.1, 0.81), "Ceramic")
    finish("SM_Desk")


def chair():
    box("seat", (0.44, 0.44, 0.04), (0, 0, 0.46), "Wood", 0.01)
    for x in (-0.19, 0.19):
        for y in (-0.19, 0.19):
            box("leg", (0.035, 0.035, 0.46), (x, y, 0.23), "Wood", 0.006)
    for y in (-0.19, 0.19):
        box("post", (0.035, 0.035, 0.5), (-0.19, y, 0.72), "Wood", 0.006)
    for z in (0.75, 0.92):
        box("slat", (0.02, 0.38, 0.06), (-0.19, 0, z), "Wood", 0.005)
    finish("SM_Chair")


def table():
    box("top", (0.8, 1.2, 0.035), (0, 0, 0.74), "Wood", 0.01)
    for x in (-0.35, 0.35):
        for y in (-0.55, 0.55):
            box("leg", (0.05, 0.05, 0.72), (x, y, 0.36), "Wood", 0.008)
    box("apron", (0.7, 1.1, 0.08), (0, 0, 0.68), "Wood", 0.006)
    finish("SM_Table")


def wardrobe():
    box("body", (0.6, 1.0, 2.0), (0, 0, 1.0), "Wood", 0.01)
    for y in (-0.25, 0.25):
        box("door", (0.02, 0.48, 1.92), (0.305, y, 1.0), "Wood", 0.006, 3)
        box("handle", (0.025, 0.015, 0.18), (0.325, y * 0.12, 1.05), "Metal", 0.004)
    box("plinth", (0.58, 0.98, 0.08), (0, 0, 0.04), "DarkWood", 0.004)
    finish("SM_Wardrobe")


def bookshelf():
    box("back", (0.02, 0.9, 1.9), (-0.15, 0, 0.95), "DarkWood", 0)
    for y in (-0.44, 0.44):
        box("side", (0.3, 0.02, 1.9), (0, y, 0.95), "Wood", 0.004)
    import random
    random.seed(41)
    for k in range(5):
        z = 0.06 + k * 0.42
        box("shelf", (0.3, 0.88, 0.02), (0, 0, z), "Wood", 0.003)
        y = -0.42
        while y < 0.4:
            t = random.uniform(0.025, 0.05)
            hgt = random.uniform(0.22, 0.32)
            if random.random() > 0.12:
                box("book", (0.2, t, hgt), (0.02, y + t / 2, z + 0.01 + hgt / 2), random.choice(["Fabric", "Paint", "Linen", "DarkWood"]), 0.003)
            y += t + 0.002
    finish("SM_Bookshelf")


def sofa():
    box("base", (0.9, 2.0, 0.42), (0, 0, 0.21), "Fabric", 0.03)
    cushion("back", (0.22, 1.9, 0.5), (-0.34, 0, 0.62), "Fabric")
    for y in (-0.95, 0.95):
        cushion("arm", (0.88, 0.18, 0.28), (0, y, 0.52), "Fabric")
    for y in (-0.45, 0.45):
        cushion("seat", (0.62, 0.88, 0.16), (0.08, y, 0.48), "Fabric")
    finish("SM_Sofa")


def tv():
    box("cabinet", (0.42, 1.4, 0.5), (0, 0, 0.25), "DarkWood", 0.01)
    box("screen", (0.05, 1.1, 0.64), (-0.05, 0, 0.88), "Metal", 0.008)
    box("glass", (0.006, 1.06, 0.6), (-0.02, 0, 0.88), "Screen", 0)
    box("stand", (0.18, 0.3, 0.06), (-0.05, 0, 0.53), "Metal", 0.004)
    finish("SM_TV")


def kitchen():
    # 2.4 m run of base units with worktop, sink, hob, wall units.
    box("units", (0.58, 2.4, 0.86), (0, 0, 0.43), "Paint", 0.006)
    for i in range(4):
        y = -0.9 + i * 0.6
        box("front", (0.02, 0.58, 0.7), (0.3, y, 0.47), "Paint", 0.006, 3)
        box("handle", (0.025, 0.12, 0.015), (0.32, y, 0.76), "Metal", 0.004)
    box("plinth", (0.5, 2.4, 0.1), (-0.03, 0, 0.05), "DarkWood", 0)
    box("worktop", (0.62, 2.44, 0.04), (0.02, 0, 0.88), "Wood", 0.006)
    box("sink", (0.42, 0.5, 0.02), (0.02, -0.6, 0.905), "Metal", 0.01)
    cyl("tap", 0.012, 0.3, (-0.2, -0.6, 1.05), "Metal")
    for x, y in ((-0.1, 0.45), (0.12, 0.45), (-0.1, 0.75), (0.12, 0.75)):
        cyl("ring", 0.08, 0.012, (x, y, 0.905), "Metal")
    box("wallunits", (0.34, 2.4, 0.7), (-0.12, 0, 1.85), "Paint", 0.006)
    for i in range(4):
        box("wallfront", (0.02, 0.58, 0.66), (0.06, -0.9 + i * 0.6, 1.85), "Paint", 0.006, 3)
    finish("SM_Kitchen")


def fridge():
    box("body", (0.65, 0.6, 1.8), (0, 0, 0.9), "Ceramic", 0.02)
    box("seam", (0.01, 0.6, 0.01), (0.326, 0, 1.15), "Metal", 0)
    box("handle", (0.04, 0.03, 0.4), (0.34, -0.25, 1.4), "Metal", 0.008)
    box("handle2", (0.04, 0.03, 0.3), (0.34, -0.25, 0.85), "Metal", 0.008)
    finish("SM_Fridge")


def skirting():
    # 1 m of skirting board, tiled along walls by the game.
    box("board", (0.018, 1.0, 0.12), (0, 0, 0.06), "Paint", 0.004)
    finish("SM_Skirting")


def lamp():
    # Ceiling pendant: flex and fabric shade.
    cyl("flex", 0.004, 0.5, (0, 0, -0.25), "Metal", verts=8)
    bpy.ops.mesh.primitive_cone_add(vertices=32, radius1=0.22, radius2=0.12, depth=0.22, location=(0, 0, -0.55))
    bpy.context.active_object.data.materials.append(mat("Linen"))
    finish("SM_Pendant")


if __name__ == "__main__":
    for build in (door, window, bed, desk, chair, table, wardrobe, bookshelf, sofa, tv, kitchen, fridge, skirting, lamp):
        clear()
        build()
    print("HSII Blender: done")
