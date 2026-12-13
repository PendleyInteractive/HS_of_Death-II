"""Model the pieces the house needs (door leaf, stairs, railing, candle, pills, fuse box, landline, boiler,
crate, bath, basin) in Blender and export FBX.

Run headless:  D:\\blender.exe --background --factory-startup --python Tools/blender/house_props.py -- <out_dir>

Metres, origin on the floor, facing +X. Slots name a finish the game maps to its paints.
"""
import math
import os
import sys

import bpy

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flat_props as fp  # noqa: E402


def door_leaf():
    # Origin at the hinge edge: the leaf runs from y=0 to y=0.86 and swings about the z axis.
    fp.box("leaf", (0.04, 0.86, 2.04), (0, 0.43, 1.02), "Paint", 0.004)
    for z in (0.55, 1.45):
        for y in (0.23, 0.63):
            fp.box("panel", (0.012, 0.3, 0.7 if z < 1 else 0.62), (0.022, y, z), "Paint", 0.006, 3)
            fp.box("panelb", (0.012, 0.3, 0.7 if z < 1 else 0.62), (-0.022, y, z), "Paint", 0.006, 3)
    for x in (0.045, -0.045):
        fp.cyl("knob", 0.026, 0.05, (x, 0.78, 1.0), "Metal", rot=(0, math.pi / 2, 0))
    fp.finish("SM_DoorLeaf")


def stairs():
    # 17 steps of 0.2 m rise and 0.3 m going: 3.4 m up over 5.1 m, rising toward +X, 1.2 m wide.
    for k in range(17):
        fp.box("tread", (0.32, 1.2, 0.04), (k * 0.3 + 0.15, 0, (k + 1) * 0.2 - 0.02), "Wood", 0.006)
        fp.box("riser", (0.02, 1.16, 0.2), (k * 0.3 + 0.01, 0, k * 0.2 + 0.1), "Paint", 0.003)
    for y in (-0.62, 0.62):
        s = fp.box("stringer", (5.9, 0.05, 0.3), (2.55, y, 1.6), "DarkWood", 0.006)
        s.rotation_euler = (0, -math.atan2(3.4, 5.1), 0)
    fp.box("fill", (5.1, 1.16, 0.02), (2.55, 0, 0.01), "DarkWood", 0)
    fp.finish("SM_Stairs")


def railing():
    # One metre of banister along Y: top rail, bottom rail and spindles.
    fp.box("top", (0.07, 1.0, 0.05), (0, 0, 0.95), "DarkWood", 0.01)
    fp.box("bottom", (0.05, 1.0, 0.04), (0, 0, 0.06), "DarkWood", 0.006)
    for i in range(8):
        fp.box("spindle", (0.025, 0.025, 0.88), (0, -0.44 + i * 0.125, 0.5), "Paint", 0.004)
    fp.finish("SM_Railing")


def candle():
    fp.cyl("dish", 0.07, 0.015, (0, 0, 0.008), "Metal")
    fp.cyl("wax", 0.03, 0.16, (0, 0, 0.095), "Ceramic")
    fp.cyl("wick", 0.003, 0.02, (0, 0, 0.185), "Glass", verts=6)
    fp.finish("SM_Candle")


def pills():
    fp.cyl("bottle", 0.022, 0.08, (0, 0, 0.04), "Pills")
    fp.cyl("cap", 0.024, 0.02, (0, 0, 0.09), "Ceramic")
    fp.box("label", (0.002, 0.03, 0.04), (0.022, 0, 0.04), "Linen", 0)
    fp.finish("SM_Pills")


def fusebox():
    fp.box("case", (0.14, 0.5, 0.6), (0.07, 0, 1.6), "Metal", 0.01)
    fp.box("lid", (0.02, 0.46, 0.56), (0.15, 0, 1.6), "Paint", 0.006)
    fp.box("lever", (0.04, 0.04, 0.12), (0.18, 0.15, 1.62), "Fuse", 0.008)
    fp.cyl("conduit", 0.02, 1.2, (0.05, -0.2, 2.5), "Metal")
    fp.finish("SM_FuseBox")


def landline():
    # A hall table with an old corded telephone on it.
    fp.box("top", (0.36, 0.7, 0.03), (0, 0, 0.8), "Wood", 0.006)
    for x in (-0.15, 0.15):
        for y in (-0.31, 0.31):
            fp.box("leg", (0.03, 0.03, 0.79), (x, y, 0.395), "Wood", 0.004)
    fp.box("shelf", (0.32, 0.64, 0.02), (0, 0, 0.25), "Wood", 0.004)
    fp.box("base", (0.18, 0.2, 0.07), (0.02, -0.1, 0.85), "Phone", 0.02)
    hand = fp.box("handset", (0.05, 0.22, 0.05), (0.02, -0.1, 0.905), "Phone", 0.02)
    hand.name = "handset"
    fp.box("dial", (0.002, 0.08, 0.08), (0.115, -0.1, 0.86), "Ceramic", 0)
    fp.finish("SM_Landline")


def boiler():
    fp.box("body", (0.4, 0.6, 0.9), (0.2, 0, 1.45), "Ceramic", 0.02)
    for y in (-0.15, 0, 0.15):
        fp.cyl("pipe", 0.02, 1.0, (0.15, y, 0.5), "Metal")
    fp.box("panel", (0.01, 0.3, 0.1), (0.405, 0, 1.2), "Screen", 0)
    fp.finish("SM_Boiler")


def crate():
    fp.box("box", (0.6, 0.5, 0.45), (0, 0, 0.225), "Cardboard", 0.01)
    fp.box("tape", (0.61, 0.06, 0.005), (0, 0, 0.452), "Linen", 0)
    fp.box("box2", (0.45, 0.4, 0.35), (0.02, 0.02, 0.63), "Cardboard", 0.01)
    fp.finish("SM_Crate")


def bath():
    fp.box("tub", (1.7, 0.75, 0.55), (0, 0, 0.275), "Ceramic", 0.06, 3)
    fp.box("inside", (1.5, 0.58, 0.02), (0, 0, 0.56), "Glass", 0)
    fp.cyl("tap", 0.015, 0.25, (-0.78, 0, 0.66), "Metal")
    fp.finish("SM_Bath")


def basin():
    fp.cyl("pedestal", 0.1, 0.75, (0, 0, 0.375), "Ceramic")
    fp.box("bowl", (0.45, 0.55, 0.14), (0.02, 0, 0.82), "Ceramic", 0.05, 3)
    fp.box("mirror", (0.02, 0.5, 0.7), (-0.2, 0, 1.45), "Glass", 0.01)
    fp.finish("SM_Basin")


if __name__ == "__main__":
    for build in (door_leaf, stairs, railing, candle, pills, fusebox, landline, boiler, crate, bath, basin):
        fp.clear()
        build()
    print("HSII Blender: house done")
