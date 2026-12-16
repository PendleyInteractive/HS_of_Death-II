"""Model the house's joinery and fittings at period detail and export GLBs beside the Poly Haven props.

  SM_DoorLeaf     six-panel door with fielded panels, brass knob, rose, escutcheon and hinges (replaces the flat leaf)
  SM_DoorCasing   jamb linings and moulded architraves on both faces, plinth blocks and corner rosettes
  SM_Radiator     cast-iron column radiator with valve and pipes
  SM_CeilingRose  turned plaster ceiling rose with a ring of leaves, for the pendants
  SM_DadoRail     1 m of moulded rail on both faces of a 20 cm wall (the game stretches it along each wall)
  SM_Phone        the player's phone: rounded body, glass screen (slot "Screen"), camera bump
  SM_Hardback     a worn cloth hardback (slot "Cover" for its colour)
  SM_CashBox      the basement cash box with four combination wheels, and SM_CashBoxLid (hidden when it opens)
  SM_MeterKey     the brass meter key
  SM_BatteryPack  a phone power bank with charge LEDs and a short cable

Metres, origin on the floor (ceiling pieces: origin at the ceiling), front +X, like every other prop.
Surfaces use the Poly Haven plaster scan (CC0) for its fine normal and roughness only.

Run headless:
  D:\\blender.exe --background --factory-startup --python Tools/blender/house_detail.py -- <Downloads-PolyHaven> <out dir> [SM_A,SM_B]
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

ARGS = sys.argv[sys.argv.index("--") + 1:]
SRC, OUT = ARGS[0], ARGS[1]
ONLY = set(ARGS[2].split(",")) if len(ARGS) > 2 else None
os.makedirs(OUT, exist_ok=True)


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def paint(name, rgb, rough, metal=0.0, grain=0.35):
    """A painted (or metal) finish: flat colour, with the plaster scan's fine normal so it doesn't read as plastic."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    if grain:
        tex = nt.nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(os.path.join(SRC, "white_plaster_rough_01", "white_plaster_rough_01_nor_dx_2k.jpg"))
        tex.image.colorspace_settings.name = "Non-Color"
        nmap = nt.nodes.new("ShaderNodeNormalMap")
        nmap.inputs["Strength"].default_value = grain
        nt.links.new(tex.outputs[0], nmap.inputs["Color"])
        nt.links.new(nmap.outputs[0], b.inputs["Normal"])
    return m


def obj_from(name, bm, mat, smooth=False):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(mat)
    if smooth:
        for p in o.data.polygons:
            p.use_smooth = True
    return o


def box(name, lo, hi, mat, bevel=0.0, segs=2):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector(((lo[0] + hi[0]) / 2 + v.co.x * (hi[0] - lo[0]), (lo[1] + hi[1]) / 2 + v.co.y * (hi[1] - lo[1]),
                       (lo[2] + hi[2]) / 2 + v.co.z * (hi[2] - lo[2])))
    if bevel:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(bevel, min(h - l for l, h in zip(lo, hi)) * 0.45),
                        segments=segs, affect="EDGES", profile=0.5)
    return obj_from(name, bm, mat)


def cyl(name, r, depth, at, mat, axis="Z", verts=32):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=verts, radius1=r, radius2=r, depth=depth)
    rot = {"Z": None, "X": ("Y", math.pi / 2), "Y": ("X", math.pi / 2)}[axis]
    if rot:
        from mathutils import Matrix
        bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(rot[1], 3, rot[0]))
    bmesh.ops.translate(bm, verts=bm.verts, vec=Vector(at))
    return obj_from(name, bm, mat, smooth=True)


def sphere(name, r, at, mat, scale=(1, 1, 1)):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=14, radius=r)
    for v in bm.verts:
        v.co = Vector((v.co.x * scale[0] + at[0], v.co.y * scale[1] + at[1], v.co.z * scale[2] + at[2]))
    return obj_from(name, bm, mat, smooth=True)


def extrude(name, profile, place, a0, a1, mat, cap=True):
    """Sweep a closed 2D profile [(u, t), ...] along a straight run from a0 to a1; place(u, t, a) -> (x, y, z)."""
    bm = bmesh.new()
    rings = [[bm.verts.new(place(u, t, a)) for u, t in profile] for a in (a0, a1)]
    n = len(profile)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new([rings[0][i], rings[0][j], rings[1][j], rings[1][i]])
    if cap:
        bm.faces.new(rings[0][::-1])
        bm.faces.new(rings[1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return obj_from(name, bm, mat)


def lathe(name, profile, mat, steps=72):
    """Spin an open profile [(r, z), ...] (r from the axis outward) a full turn about Z."""
    bm = bmesh.new()
    prev = [bm.verts.new((r, 0, z)) for r, z in profile]
    first = prev
    for k in range(1, steps + 1):
        a = 2 * math.pi * k / steps
        cur = first if k == steps else [bm.verts.new((r * math.cos(a), r * math.sin(a), z)) for r, z in profile]
        for i in range(len(profile) - 1):
            quad = [prev[i], prev[i + 1], cur[i + 1], cur[i]]
            if len(set(quad)) == 4:
                bm.faces.new(quad)
        prev = cur
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return obj_from(name, bm, mat, smooth=True)


def fielded_panel(name, y0, y1, z0, z1, mat, flat=0.007, field=0.013, slope=0.04):
    """A raised-and-fielded panel on both faces: a thin margin rising to a flat field, centred on x=0."""
    bm = bmesh.new()
    rings = {}
    for side in (-1, 1):
        outer = [(y0, z0), (y1, z0), (y1, z1), (y0, z1)]
        inner = [(y0 + slope, z0 + slope), (y1 - slope, z0 + slope), (y1 - slope, z1 - slope), (y0 + slope, z1 - slope)]
        rings[side] = ([bm.verts.new((side * flat, y, z)) for y, z in outer],
                       [bm.verts.new((side * field, y, z)) for y, z in inner])
    for side in (-1, 1):
        o, i = rings[side]
        for k in range(4):
            q = [o[k], o[(k + 1) % 4], i[(k + 1) % 4], i[k]]
            bm.faces.new(q if side > 0 else q[::-1])
        bm.faces.new(i if side > 0 else i[::-1])
    a, b = rings[-1][0], rings[1][0]
    for k in range(4):
        bm.faces.new([a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k]])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return obj_from(name, bm, mat)


def unwrap(parts):
    for o in parts:
        bpy.ops.object.select_all(action="DESELECT")
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.cube_project(cube_size=1.0)
        bpy.ops.object.mode_set(mode="OBJECT")


def export(name, parts, size, mirror_y=False):
    """mirror_y: Unreal's glTF import flips Y, so a part that must keep its side (the door's hinge) is built mirrored."""
    unwrap(parts)
    if mirror_y:
        for o in parts:
            for v in o.data.vertices:
                v.co.y = -v.co.y
            o.data.flip_normals()
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    bpy.context.active_object.name = name
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name + ".glb"), export_format="GLB", export_apply=True)
    preview(name, size)
    print(f"HSII_DETAIL {name} size_m={size[0]:.2f}x{size[1]:.2f}x{size[2]:.2f}")


def preview(name, size):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.render.resolution_x, scene.render.resolution_y = 480, 360
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    d = max(size) * 2.0
    lo, hi = Vector((1e9,) * 3), Vector((-1e9,) * 3)
    for o in scene.objects:
        if o.type == "MESH":
            for c in o.bound_box:
                w = o.matrix_world @ Vector(c)
                lo, hi = Vector(map(min, lo, w)), Vector(map(max, hi, w))
    target = (lo + hi) / 2
    cam.location = target + Vector((d, -d * 0.55, d * 0.3))
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    scene.render.filepath = os.path.join(OUT, name + ".png")
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(cam)


# ---------------------------------------------------------------- joinery
DOOR_PAINT = (0.16, 0.1, 0.065)  # deep brown gloss paint, the doors of an old terrace
TRIM_PAINT = (0.78, 0.74, 0.64)  # cream woodwork


def door_leaf():
    """Hinge edge at the origin: the leaf runs y 0..0.86, 4 cm thick, swinging about z."""
    clear()
    wood = paint("DoorPaint", DOOR_PAINT, 0.32)
    brass = paint("Brass", (0.62, 0.45, 0.2), 0.28, metal=1.0, grain=0.0)
    t, W, H = 0.02, 0.86, 2.04
    parts = []
    # Frame: stiles, rails and the centre muntin, with small rounded arrises.
    stile = 0.11
    rails = [(0.0, 0.22), (0.86, 1.04), (1.62, 1.72), (1.93, H)]
    parts.append(box("stileH", (-t, 0, 0), (t, stile, H), wood, 0.003))
    parts.append(box("stileL", (-t, W - stile, 0), (t, W, H), wood, 0.003))
    for z0, z1 in rails:
        parts.append(box("rail", (-t, stile, z0), (t, W - stile, z1), wood, 0.003))
    sections = [(rails[i][1], rails[i + 1][0]) for i in range(3)]
    for z0, z1 in sections:
        parts.append(box("muntin", (-t, W / 2 - 0.05, z0), (t, W / 2 + 0.05, z1), wood, 0.003))
        for y0, y1 in ((stile, W / 2 - 0.05), (W / 2 + 0.05, W - stile)):
            parts.append(fielded_panel("panel", y0, y1, z0, z1, wood))
            # A small bolection bead where each panel meets the frame, both faces.
            for side in (-1, 1):
                x = side * (t + 0.003)
                parts.append(box("beadB", (min(x, side * t), y0, z0), (max(x, side * t), y1, z0 + 0.012), wood, 0.002))
                parts.append(box("beadT", (min(x, side * t), y0, z1 - 0.012), (max(x, side * t), y1, z1), wood, 0.002))
                parts.append(box("beadL", (min(x, side * t), y0, z0), (max(x, side * t), y0 + 0.012, z1), wood, 0.002))
                parts.append(box("beadR", (min(x, side * t), y1 - 0.012, z0), (max(x, side * t), y1, z1), wood, 0.002))
    # Brass: knob and rose on both faces, an escutcheon under each, three butt hinges on the hinge edge.
    for side in (-1, 1):
        parts.append(cyl("rose", 0.03, 0.008, (side * (t + 0.004), W - 0.065, 0.95), brass, axis="X"))
        parts.append(cyl("neck", 0.009, 0.04, (side * (t + 0.022), W - 0.065, 0.95), brass, axis="X"))
        parts.append(sphere("knob", 0.028, (side * (t + 0.055), W - 0.065, 0.95), brass, (0.7, 1, 1)))
        parts.append(box("escutcheon", (side * t - 0.002 if side > 0 else -t - 0.004, W - 0.075, 0.84),
                         (side * t + 0.004 if side > 0 else -t + 0.002, W - 0.055, 0.89), brass, 0.002))
    for z in (0.2, 1.02, 1.84):
        parts.append(box("hinge", (-0.012, -0.004, z), (0.012, 0.012, z + 0.1), brass, 0.002))
        parts.append(cyl("knuckle", 0.006, 0.1, (0, -0.004, z + 0.05), brass))
    export("SM_DoorLeaf", parts, Vector((0.12, 0.9, 2.05)), mirror_y=True)


def door_casing():
    """For a 1 m doorway, 2.15 m high, in a 20 cm wall: origin at the doorway's centre on the floor, opening along Y."""
    clear()
    trim = paint("Trim", TRIM_PAINT, 0.4)
    parts = []
    half, wall, top = 0.5, 0.1, 2.15
    # Jamb and head linings, flush with the plaster.
    for s in (-1, 1):
        parts.append(box("jamb", (-wall, s * half - (0.02 if s > 0 else 0), 0), (wall, s * half + (0 if s > 0 else 0.02), top), trim, 0.002))
    parts.append(box("head", (-wall, -half, top - 0.02), (wall, half, top), trim, 0.002))
    # Architrave profile across its 7.5 cm face (u) and off the wall (t): a bead at the opening, a quirk,
    # a long ogee rising to a rounded back edge.
    prof = [(0.0, 0.0), (0.0, 0.011), (0.002, 0.015), (0.006, 0.017), (0.01, 0.015), (0.012, 0.011), (0.015, 0.012)]
    for k in range(1, 9):
        a = k / 9
        prof.append((0.015 + a * 0.045, 0.012 + 0.009 * (0.5 - 0.5 * math.cos(a * math.pi))))
    prof += [(0.064, 0.022), (0.07, 0.023), (0.074, 0.02), (0.075, 0.012), (0.075, 0.0)]
    inner, width, plinth, block = half - 0.01, 0.075, 0.2, 0.085
    for f in (-1, 1):
        x0 = f * wall
        for s in (-1, 1):
            parts.append(extrude("leg", prof, lambda u, tt, z, s=s, f=f: (f * (wall + tt), s * (inner + u), z),
                                 plinth, top - 0.01, trim))
            # Plinth block at the foot (the skirting butts into it) and a corner block with a turned rosette.
            y0, y1 = sorted((s * (inner - 0.005), s * (inner + width + 0.01)))
            parts.append(box("plinth", (min(x0, f * (wall + 0.028)), y0, 0),
                             (max(x0, f * (wall + 0.028)), y1, plinth), trim, 0.004))
            y0, y1 = sorted((s * inner, s * (inner + block)))
            parts.append(box("corner", (min(x0, f * (wall + 0.026)), y0, top - 0.01), (max(x0, f * (wall + 0.026)), y1, top - 0.01 + block),
                             trim, 0.003))
            yc, zc = s * (inner + block / 2), top - 0.01 + block / 2
            parts.append(cyl("rosette", 0.028, 0.008, (f * (wall + 0.03), yc, zc), trim, axis="X", verts=36))
            parts.append(sphere("boss", 0.012, (f * (wall + 0.034), yc, zc), trim, (0.5, 1, 1)))
        parts.append(extrude("headArch", prof, lambda u, tt, y, f=f: (f * (wall + tt), y, top - 0.01 + u),
                             -inner, inner, trim))
    export("SM_DoorCasing", parts, Vector((0.26, 1.2, 2.25)))


def radiator():
    """A twelve-section column radiator, 0.62 m tall, standing 3 cm off the wall: back at x -0.05, front +X."""
    clear()
    iron = paint("Iron", (0.74, 0.71, 0.63), 0.42, grain=0.6)
    parts = []
    n, pitch = 12, 0.062
    y0 = -(n - 1) * pitch / 2
    for i in range(n):
        y = y0 + i * pitch
        for x in (-0.022, 0.022):
            parts.append(cyl("col", 0.017, 0.46, (x, y, 0.37), iron, verts=16))
            parts.append(sphere("capT", 0.017, (x, y, 0.6), iron))
            parts.append(sphere("capB", 0.017, (x, y, 0.14), iron))
        parts.append(box("web", (-0.022, y - 0.004, 0.16), (0.022, y + 0.004, 0.58), iron, 0.002))
    for z in (0.15, 0.59):
        parts.append(cyl("hub", 0.021, (n - 1) * pitch + 0.03, (0, 0, z), iron, axis="Y", verts=20))
    for y in (y0, -y0):
        parts.append(box("foot", (-0.035, y - 0.025, 0.0), (0.035, y + 0.025, 0.13), iron, 0.006))
    # Valve and pipe down through the floor at the left end.
    ye = -y0 + 0.05
    parts.append(cyl("tail", 0.011, 0.05, (0, ye - 0.025, 0.15), iron, axis="Y", verts=16))
    parts.append(cyl("valve", 0.016, 0.07, (0, ye, 0.15), iron, verts=20))
    parts.append(cyl("wheel", 0.022, 0.012, (0, ye, 0.2), iron, verts=24))
    parts.append(cyl("pipe", 0.011, 0.12, (0, ye, 0.06), iron, verts=16))
    export("SM_Radiator", parts, Vector((0.1, 0.85, 0.63)))


def ceiling_rose():
    """Origin at the ceiling, hanging down: a turned plaster rose 44 cm across with a ring of leaves."""
    clear()
    plaster = paint("RosePlaster", (0.8, 0.77, 0.7), 0.7, grain=0.5)
    prof = [(0.0, -0.045), (0.018, -0.045), (0.026, -0.04), (0.03, -0.03), (0.034, -0.026), (0.05, -0.024),
            (0.058, -0.03), (0.064, -0.032), (0.07, -0.028), (0.076, -0.02), (0.1, -0.018), (0.14, -0.022),
            (0.15, -0.026), (0.158, -0.024), (0.164, -0.016), (0.18, -0.012), (0.195, -0.012), (0.2, -0.016),
            (0.206, -0.012), (0.212, -0.006), (0.22, -0.002), (0.22, 0.0)]
    parts = [lathe("rose", prof, plaster)]
    for k in range(16):
        a = 2 * math.pi * k / 16
        parts.append(sphere("leaf", 0.022, (0.12 * math.cos(a), 0.12 * math.sin(a), -0.021), plaster, (1.6, 0.6, 0.35)))
        parts[-1].rotation_euler = (0, 0, 0)
        bm_obj = parts[-1]
        for v in bm_obj.data.vertices:  # turn each leaf to point outward
            x, y = v.co.x - 0.12 * math.cos(a), v.co.y - 0.12 * math.sin(a)
            v.co.x = 0.12 * math.cos(a) + x * math.cos(a) - y * math.sin(a)
            v.co.y = 0.12 * math.sin(a) + x * math.sin(a) + y * math.cos(a)
    export("SM_CeilingRose", parts, Vector((0.44, 0.44, 0.05)))


def dado_rail():
    """1 m of rail centred on a 20 cm wall, moulded on both faces; origin at the rail's centre height."""
    clear()
    trim = paint("Trim", TRIM_PAINT, 0.4)
    wall = 0.1
    half = [(wall - 0.001, -0.025), (wall + 0.006, -0.024), (wall + 0.01, -0.018), (wall + 0.012, -0.012),
            (wall + 0.016, -0.008), (wall + 0.019, -0.002), (wall + 0.019, 0.004), (wall + 0.016, 0.01),
            (wall + 0.012, 0.012), (wall + 0.014, 0.016), (wall + 0.012, 0.02), (wall + 0.006, 0.022), (wall - 0.001, 0.022)]
    section = [(-x, z) for x, z in reversed(half)] + half
    parts = [extrude("dado", section, lambda x, z, y: (x, y, z), -0.5, 0.5, trim)]
    export("SM_DadoRail", parts, Vector((0.24, 1.0, 0.05)))


def phone():
    """The player's phone, 7.4 x 15.4 x 0.8 cm, screen facing -X (toward the camera), origin at its centre."""
    clear()
    body = paint("Body", (0.035, 0.036, 0.04), 0.3, metal=0.7, grain=0.0)
    glass = paint("Screen", (0.01, 0.012, 0.016), 0.05, grain=0.0)
    lens = paint("Lens", (0.005, 0.005, 0.006), 0.08, grain=0.0)
    W, H, T, R = 0.074, 0.154, 0.008, 0.011

    def rounded(w, h, r, steps=10):
        pts = []
        for cy, cz, a0 in ((w / 2 - r, h / 2 - r, 0), (-w / 2 + r, h / 2 - r, 90), (-w / 2 + r, -h / 2 + r, 180), (w / 2 - r, -h / 2 + r, 270)):
            for k in range(steps + 1):
                a = math.radians(a0 + 90 * k / steps)
                pts.append((cy + r * math.cos(a), cz + r * math.sin(a)))
        return pts

    outline = rounded(W, H, R)
    parts = [extrude("body", [(y, z) for y, z in outline], lambda y, z, x: (x, y, z), -T / 2, T / 2, body)]
    bm_o = parts[0]
    screen = rounded(W - 0.006, H - 0.006, R - 0.003)
    parts.append(extrude("screen", screen, lambda y, z, x: (x, y, z), -T / 2 - 0.0006, -T / 2 + 0.0004, glass))
    bump = rounded(0.03, 0.03, 0.007, 6)
    parts.append(extrude("bump", [(y + W / 2 - 0.022, z + H / 2 - 0.022) for y, z in bump],
                         lambda y, z, x: (x, y, z), T / 2 - 0.0005, T / 2 + 0.0016, body))
    for dy, dz in ((-0.007, 0.007), (0.006, -0.006)):
        parts.append(cyl("lens", 0.0045, 0.002, (T / 2 + 0.0024, W / 2 - 0.022 + dy, H / 2 - 0.022 + dz), lens, axis="X", verts=24))
    for z in (0.03, 0.01):  # side buttons
        parts.append(box("button", (-0.0015, W / 2 - 0.0005, z), (0.0015, W / 2 + 0.0012, z + 0.014), body, 0.0006))
    bpy.ops.object.select_all(action="DESELECT")
    bm_o.select_set(True)
    bpy.context.view_layer.objects.active = bm_o
    bev = bm_o.modifiers.new("round", "BEVEL")
    bev.width, bev.segments, bev.limit_method = 0.0022, 3, "ANGLE"
    bpy.ops.object.modifier_apply(modifier="round")
    for p in bm_o.data.polygons:
        p.use_smooth = True
    export("SM_Phone", parts, Vector((0.01, 0.075, 0.155)))


# ---------------------------------------------------------------- things you pick up
def hardback():
    """A worn cloth hardback, 17 x 25 x 3.5 cm: boards proud of the page block, a rounded spine (slot "Cover" takes the colour)."""
    clear()
    cover = paint("Cover", (0.22, 0.05, 0.04), 0.75, grain=0.9)
    pages = paint("Pages", (0.72, 0.66, 0.52), 0.9, grain=0.6)
    W, D, T, B = 0.17, 0.25, 0.035, 0.0025  # width (x), length (y), thickness, board
    parts = [box("board_lo", (-W / 2, -D / 2, 0), (W / 2, D / 2, B), cover, 0.0012),
             box("board_hi", (-W / 2, -D / 2, T - B), (W / 2, D / 2, T), cover, 0.0012),
             box("block", (-W / 2 + 0.006, -D / 2 + 0.004, B), (W / 2 - 0.003, D / 2 - 0.004, T - B), pages, 0.001)]
    # Rounded spine along -X.
    prof = [(-W / 2 - 0.004 * math.sin(math.pi * k / 12), T / 2 - (T / 2) * math.cos(math.pi * k / 12)) for k in range(13)]
    prof += [(-W / 2 + 0.004, T), (-W / 2 + 0.004, 0)]
    parts.append(extrude("spine", prof, lambda x, z, y: (x, y, z), -D / 2, D / 2, cover))
    # Two raised bands on the spine and a stamped title panel.
    for y in (-0.08, 0.08):
        parts.append(cyl("band", 0.0012, T * 0.9, (-W / 2 - 0.0035, y, T / 2), cover, axis="Z", verts=8))
    export("SM_Hardback", parts, Vector((W, D, T)))


def cash_box():
    """A steel cash box with four combination wheels on its front (+X): body (open top) and a separate lid."""
    clear()
    steel = paint("Steel", (0.07, 0.1, 0.085), 0.42, metal=0.55, grain=0.5)
    inside = paint("Inside", (0.02, 0.022, 0.02), 0.7, grain=0.3)
    brass = paint("Brass", (0.55, 0.38, 0.12), 0.3, metal=1.0, grain=0.15)
    X, Y, H, t = 0.24, 0.34, 0.11, 0.004
    parts = [box("floor", (-X / 2, -Y / 2, 0), (X / 2, Y / 2, t), steel, 0.002)]
    for sx in (-1, 1):
        parts.append(box("wx", (sx * X / 2 - (t if sx > 0 else 0), -Y / 2, 0), (sx * X / 2 + (0 if sx > 0 else t), Y / 2, H), steel, 0.0015))
    for sy in (-1, 1):
        parts.append(box("wy", (-X / 2, sy * Y / 2 - (t if sy > 0 else 0), 0), (X / 2, sy * Y / 2 + (0 if sy > 0 else t), H), steel, 0.0015))
    parts.append(box("lining", (-X / 2 + t, -Y / 2 + t, t), (X / 2 - t, Y / 2 - t, t + 0.002), inside))
    # The dial plate and four numbered wheels, proud of the front.
    parts.append(box("plate", (X / 2, -0.06, 0.03), (X / 2 + 0.004, 0.06, 0.08), brass, 0.0015))
    for k in range(4):
        y = -0.039 + k * 0.026
        parts.append(cyl("wheel", 0.011, 0.016, (X / 2 + 0.006, y, 0.055), brass, axis="Y", verts=20))
        for n in range(10):  # knurled ridges
            a = 2 * math.pi * n / 10
            parts.append(box("ridge", (X / 2 + 0.006 + 0.0105 * math.cos(a) - 0.0012, y - 0.008, 0.055 + 0.0105 * math.sin(a) - 0.0012),
                             (X / 2 + 0.006 + 0.0105 * math.cos(a) + 0.0012, y + 0.008, 0.055 + 0.0105 * math.sin(a) + 0.0012), brass))
    for sy in (-1, 1):  # hinge knuckles at the back
        parts.append(cyl("hinge", 0.005, 0.05, (-X / 2 - 0.003, sy * 0.1, H), steel, axis="Y", verts=12))
    export("SM_CashBox", parts, Vector((X, Y, H)))

    clear()
    steel = paint("Steel", (0.07, 0.1, 0.085), 0.42, metal=0.55, grain=0.5)
    brass = paint("Brass", (0.55, 0.38, 0.12), 0.3, metal=1.0, grain=0.15)
    parts = [box("lid", (-X / 2 - 0.002, -Y / 2 - 0.002, H), (X / 2 + 0.002, Y / 2 + 0.002, H + 0.012), steel, 0.004, 3)]
    parts.append(box("lip", (X / 2 + 0.002, -0.05, H - 0.012), (X / 2 + 0.006, 0.05, H + 0.01), steel, 0.0015))
    # A folding carry handle on top.
    for sy in (-1, 1):
        parts.append(box("post", (-0.008, sy * 0.06 - 0.006, H + 0.012), (0.008, sy * 0.06 + 0.006, H + 0.022), brass, 0.002))
    parts.append(cyl("grip", 0.0045, 0.13, (0, 0, H + 0.024), brass, axis="Y", verts=16))
    export("SM_CashBoxLid", parts, Vector((X, Y, H + 0.03)))


def meter_key():
    """A heavy brass meter key lying flat: a ring bow, a long shank and a notched bit (8.5 cm)."""
    clear()
    brass = paint("Brass", (0.6, 0.42, 0.14), 0.32, metal=1.0, grain=0.2)
    parts = []
    bm = bmesh.new()
    bmesh.ops.create_circle(bm, segments=1, radius=0.0)
    bm.free()
    bpy.ops.mesh.primitive_torus_add(major_radius=0.013, minor_radius=0.003, major_segments=40, minor_segments=12,
                                     location=(0, -0.03, 0.003))
    ring = bpy.context.active_object
    ring.data.materials.append(brass)
    for p in ring.data.polygons:
        p.use_smooth = True
    parts.append(ring)
    parts.append(cyl("shank", 0.0028, 0.06, (0, 0.012, 0.003), brass, axis="Y", verts=16))
    parts.append(cyl("collar", 0.0042, 0.004, (0, -0.014, 0.003), brass, axis="Y", verts=16))
    parts.append(box("bit", (0.002, 0.03, 0.0005), (0.012, 0.042, 0.0055), brass, 0.0008))
    parts.append(box("notch", (0.012, 0.033, 0.0005), (0.015, 0.036, 0.0055), brass, 0.0006))
    export("SM_MeterKey", parts, Vector((0.03, 0.085, 0.006)))


def battery_pack():
    """A phone power bank, 6.5 x 10 x 1.8 cm, soft-touch dark grey, four charge LEDs and a short cable."""
    clear()
    shell = paint("Shell", (0.045, 0.047, 0.05), 0.55, grain=0.25)
    led = paint("Led", (0.2, 0.6, 1.0), 0.2, grain=0.0)
    cable = paint("Cable", (0.85, 0.85, 0.83), 0.5, grain=0.0)
    W, L, T = 0.065, 0.1, 0.018
    body = box("body", (-W / 2, -L / 2, 0), (W / 2, L / 2, T), shell, 0.006, 4)
    for p in body.data.polygons:
        p.use_smooth = True
    parts = [body]
    for k in range(4):
        parts.append(cyl("led", 0.0011, 0.0012, (W / 2 - 0.0004, -0.012 + k * 0.006, T / 2), led, axis="X", verts=10))
    parts.append(box("port", (-0.006, L / 2 - 0.0005, T / 2 - 0.0016), (0.006, L / 2 + 0.0003, T / 2 + 0.0016), led))
    # A short white cable curling away from the port.
    pts = [(0.0, L / 2 + 0.006 + 0.03 * math.sin(a) , 0.004 + 0.0) for a in []]
    for k in range(10):
        a = k / 9 * math.pi * 1.2
        parts.append(cyl("cable", 0.0018, 0.012, (0.02 * math.sin(a), L / 2 + 0.008 + 0.02 * (1 - math.cos(a)), 0.002), cable, axis="Y", verts=10))
    export("SM_BatteryPack", parts, Vector((W, L, T)))


for name, build in (("SM_DoorLeaf", door_leaf), ("SM_DoorCasing", door_casing), ("SM_Radiator", radiator),
                    ("SM_CeilingRose", ceiling_rose), ("SM_DadoRail", dado_rail), ("SM_Phone", phone),
                    ("SM_Hardback", hardback), ("SM_CashBox", cash_box), ("SM_MeterKey", meter_key), ("SM_BatteryPack", battery_pack)):
    if ONLY is None or name in ONLY:
        build()
print("HSII_DETAIL done")
