"""Model the street (terraced house fronts, a street lamp) in Blender and export FBX.

Run headless:  D:\\blender.exe --background --factory-startup --python Tools/blender/street_props.py -- <out_dir>

Metres, origin at the foot of the front face, centred, facing +X. Material slots name a finish the game
maps to its paints: Wall, Stone, Paint, Door, Glass, Roof, Metal, Lamp.
"""
import math
import os
import sys

import bpy

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flat_props as fp  # noqa: E402  (reuses box/cyl/finish; importing builds nothing when OUT is given below)


def cut(target, size, loc):
    """Boolean a box-shaped hole out of target."""
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    c = bpy.context.active_object
    c.scale = size
    bpy.ops.object.transform_apply(scale=True)
    m = target.modifiers.new("cut", "BOOLEAN")
    m.operation = "DIFFERENCE"
    m.object = c
    bpy.context.view_layer.objects.active = target
    bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.data.objects.remove(c, do_unlink=True)


def window(y, z, w, h):
    """Sash window set 10 cm into the wall: frame, glazing bar, sill and lintel."""
    fp.box("glass", (0.02, w, h), (-0.12, y, z), "Glass", 0)
    for dy in (-w / 2, w / 2):
        fp.box("jamb", (0.06, 0.05, h), (-0.1, y + dy, z), "Paint", 0.004)
    for dz in (-h / 2, 0, h / 2):
        fp.box("rail", (0.06, w, 0.05), (-0.1, y, z + dz), "Paint", 0.004)
    fp.box("bar", (0.04, 0.03, h), (-0.1, y, z), "Paint", 0.003)
    fp.box("sill", (0.16, w + 0.14, 0.06), (0.02, y, z - h / 2 - 0.04), "Stone", 0.008)
    fp.box("lintel", (0.06, w + 0.14, 0.16), (0.01, y, z + h / 2 + 0.09), "Stone", 0.006)


def house():
    width, height = 2.1, 5.6
    wall = fp.box("wall", (0.3, width, height), (-0.15, 0, height / 2), "Wall", 0)
    door_y, win_y = -0.42, 0.45
    cut(wall, (0.5, 0.96, 2.1), (0, door_y, 1.05 + 0.18))
    for y, z, w, h in ((win_y, 1.45, 0.82, 1.15), (door_y, 3.95, 0.82, 1.15), (win_y, 3.95, 0.82, 1.15)):
        cut(wall, (0.3, w, h), (0, y, z))
    fp.box("plinth", (0.34, width, 0.2), (-0.15, 0, 0.1), "Stone", 0.01)
    fp.box("band", (0.33, width, 0.1), (-0.15, 0, 2.75), "Stone", 0.01)
    for y, z in ((win_y, 1.45), (door_y, 3.95), (win_y, 3.95)):
        window(y, z, 0.82, 1.15)
    # Recessed door with panels, step, fanlight and knocker.
    fp.box("door", (0.05, 0.9, 2.0), (-0.16, door_y, 0.18 + 1.0), "Door", 0.004)
    for z in (0.7, 1.55):
        for dy in (-0.2, 0.2):
            fp.box("panel", (0.012, 0.3, 0.62), (-0.13, door_y + dy, z), "Door", 0.006, 3)
    fp.box("fanlight", (0.02, 0.9, 0.08), (-0.12, door_y, 2.24), "Glass", 0)
    fp.cyl("knob", 0.03, 0.05, (-0.11, door_y + 0.3, 1.2), "Metal", rot=(0, math.pi / 2, 0))
    fp.box("letterbox", (0.02, 0.26, 0.05), (-0.125, door_y, 0.95), "Metal", 0.004)
    fp.box("step", (0.36, 1.1, 0.16), (0.1, door_y, 0.08), "Stone", 0.01)
    fp.box("doorlintel", (0.06, 1.1, 0.16), (0.01, door_y, 2.38), "Stone", 0.006)
    # Gutter, then the roof slope going back and up, with a chimney stack at one end.
    fp.box("gutter", (0.12, width, 0.1), (0.04, 0, height + 0.02), "Metal", 0.02)
    roof = fp.box("roof", (2.4, width + 0.02, 0.08), (-1.0, 0, height + 0.66), "Roof", 0.005)
    roof.rotation_euler = (0, math.radians(32), 0)
    fp.box("chimney", (0.5, 0.6, 1.6), (-1.4, width / 2 - 0.3, height + 1.6), "Wall", 0.01)
    for dy in (-0.12, 0.12):
        fp.cyl("pot", 0.08, 0.3, (-1.4, width / 2 - 0.3 + dy, height + 2.5), "Roof")
    fp.finish("SM_House")


def lamp():
    fp.cyl("base", 0.12, 0.5, (0, 0, 0.25), "Metal")
    fp.cyl("pole", 0.055, 4.2, (0, 0, 2.3), "Metal")
    fp.cyl("collar", 0.08, 0.12, (0, 0, 4.0), "Metal")
    fp.box("arm", (0.75, 0.05, 0.05), (0.36, 0, 4.3), "Metal", 0.01)
    fp.box("head", (0.5, 0.26, 0.1), (0.72, 0, 4.26), "Metal", 0.02)
    fp.box("light", (0.42, 0.2, 0.02), (0.72, 0, 4.2), "Lamp", 0)
    fp.finish("SM_StreetLamp")


for build in (house, lamp):
    fp.clear()
    build()
print("HSII Blender: street done")
