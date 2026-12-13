"""Bake seamless surface textures (colour, roughness, normal) from procedural Blender materials.

Run headless:  D:\\blender.exe --background --factory-startup --python Tools/blender/textures.py -- <out_dir> [size]

Noise is sampled in 4D on a double torus (u and v each mapped to a circle), so every texture tiles.
Patterns (planks, bricks, tiles) use whole counts across the tile so they tile too.
Writes T_<Name>_C.png (sRGB colour), T_<Name>_R.png (linear roughness), T_<Name>_N.png (tangent normal).
"""
import math
import os
import sys

import bpy

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = args[0] if args else os.path.join(os.getcwd(), "Saved", "Textures")
SIZE = int(args[1]) if len(args) > 1 else 1024
os.makedirs(OUT, exist_ok=True)

scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 4
scene.render.bake.margin = 0

bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete()
bpy.ops.mesh.primitive_plane_add(size=2)
plane = bpy.context.active_object


class G:
    """A tiny node-graph helper for one material."""

    def __init__(self, name):
        self.mat = bpy.data.materials.new(name)
        self.mat.use_nodes = True
        self.nt = self.mat.node_tree
        self.nt.nodes.clear()
        self.out = self.node("ShaderNodeOutputMaterial")
        self.bsdf = self.node("ShaderNodeBsdfPrincipled")
        self.link(self.bsdf, "BSDF", self.out, "Surface")
        uv = self.node("ShaderNodeTexCoord")
        sep = self.node("ShaderNodeSeparateXYZ")
        self.link(uv, "UV", sep, "Vector")
        self.u, self.v = (sep, "X"), (sep, "Y")
        self.uv = (uv, "UV")
        # Torus coordinates for seamless 4D noise.
        self.torus = {}

    def node(self, kind, **props):
        n = self.nt.nodes.new(kind)
        for k, val in props.items():
            setattr(n, k, val)
        return n

    def link(self, a, out, b, inp):
        self.nt.links.new(a.outputs[out] if isinstance(out, str) else a.outputs[out], b.inputs[inp] if isinstance(inp, str) else b.inputs[inp])

    def math(self, op, a, b=None, clamp=False):
        n = self.node("ShaderNodeMath", operation=op, use_clamp=clamp)
        for i, x in enumerate((a, b)):
            if x is None:
                continue
            if isinstance(x, tuple) and isinstance(x[0], bpy.types.Node):
                self.link(x[0], x[1], n, i)
            else:
                n.inputs[i].default_value = x
        return (n, 0)

    def wrap(self, scale, scale_v=None):
        """4D coordinates (x,y,z,w) on a double torus. scale_v stretches features (grain) when it differs."""
        scale_v = scale if scale_v is None else scale_v
        if (scale, scale_v) in self.torus:
            return self.torus[(scale, scale_v)]
        r, rv = scale / (2 * math.pi), scale_v / (2 * math.pi)
        tau = 2 * math.pi
        cu = self.math("MULTIPLY", self.math("COSINE", self.math("MULTIPLY", self.u, tau)), r)
        su = self.math("MULTIPLY", self.math("SINE", self.math("MULTIPLY", self.u, tau)), r)
        cv = self.math("MULTIPLY", self.math("COSINE", self.math("MULTIPLY", self.v, tau)), rv)
        sv = self.math("MULTIPLY", self.math("SINE", self.math("MULTIPLY", self.v, tau)), rv)
        comb = self.node("ShaderNodeCombineXYZ")
        for i, s in enumerate((cu, su, cv)):
            self.link(s[0], s[1], comb, i)
        self.torus[(scale, scale_v)] = ((comb, 0), sv)
        return self.torus[(scale, scale_v)]

    def noise(self, scale, detail=6.0, rough=0.55, distort=0.0, scale_v=None):
        vec, w = self.wrap(scale, scale_v)
        n = self.node("ShaderNodeTexNoise", noise_dimensions="4D")
        n.inputs["Scale"].default_value = 1.0
        n.inputs["Detail"].default_value = detail
        n.inputs["Roughness"].default_value = rough
        n.inputs["Distortion"].default_value = distort
        self.link(vec[0], vec[1], n, "Vector")
        self.link(w[0], w[1], n, "W")
        return (n, "Fac")

    def voronoi(self, scale, feature="F1"):
        vec, w = self.wrap(scale)
        n = self.node("ShaderNodeTexVoronoi", voronoi_dimensions="4D", feature=feature)
        n.inputs["Scale"].default_value = 1.0
        self.link(vec[0], vec[1], n, "Vector")
        self.link(w[0], w[1], n, "W")
        return (n, "Distance")

    def bricks(self, across, rows, mortar, offset=0.5, squash=1.0):
        """Brick/plank/tile pattern with whole counts across the tile. Returns (fac, colour-id)."""
        n = self.node("ShaderNodeTexBrick", offset=offset, offset_frequency=2, squash=squash, squash_frequency=2)
        n.inputs["Scale"].default_value = 1.0
        n.inputs["Mortar Size"].default_value = mortar
        n.inputs["Mortar Smooth"].default_value = 0.2
        n.inputs["Brick Width"].default_value = 1.0 / across
        n.inputs["Row Height"].default_value = 1.0 / rows
        n.inputs["Color1"].default_value = (0, 0, 0, 1)
        n.inputs["Color2"].default_value = (1, 1, 1, 1)
        self.link(self.uv[0], self.uv[1], n, "Vector")
        return self.math("SUBTRACT", 1.0, (n, "Fac")), (n, "Color")

    def ramp(self, fac, stops):
        n = self.node("ShaderNodeValToRGB")
        el = n.color_ramp.elements
        el[0].position, el[0].color = stops[0][0], stops[0][1] + (1,)
        el[1].position, el[1].color = stops[-1][0], stops[-1][1] + (1,)
        for p, c in stops[1:-1]:
            e = el.new(p)
            e.color = c + (1,)
        self.link(fac[0], fac[1], n, "Fac")
        return (n, "Color")

    def mix(self, a, b, fac, mode="MIX"):
        n = self.node("ShaderNodeMix", data_type="RGBA", blend_type=mode)
        for sock, x in (("Factor", fac), (6, a), (7, b)):
            if isinstance(x, tuple) and isinstance(x[0], bpy.types.Node):
                self.link(x[0], x[1], n, sock)
            else:
                n.inputs[sock].default_value = x
        return (n, 2)

    def finish(self, color, rough, height, strength=0.3):
        self.link(color[0], color[1], self.bsdf, "Base Color")
        if isinstance(rough, tuple) and isinstance(rough[0], bpy.types.Node):
            self.link(rough[0], rough[1], self.bsdf, "Roughness")
        else:
            self.bsdf.inputs["Roughness"].default_value = rough
        bump = self.node("ShaderNodeBump")
        bump.inputs["Strength"].default_value = strength
        bump.inputs["Distance"].default_value = 0.02
        self.link(height[0], height[1], bump, "Height")
        self.link(bump, "Normal", self.bsdf, "Normal")
        return self.mat


def grime(g, base, amount=0.35, scale=3.0):
    """Darken a colour with soft blotches of dirt."""
    dirt = g.math("POWER", g.noise(scale, 8, 0.6), 2.2)
    return g.mix(base, (0.55, 0.5, 0.45, 1), g.math("MULTIPLY", dirt, amount, True), "MULTIPLY")


def floorboards():
    g = G("FloorBoards")
    fac, _ = g.bricks(across=2, rows=8, mortar=0.006, offset=0.37)
    grain = g.noise(3, 10, 0.7, 0.4, scale_v=90)
    tone = g.ramp(grain, [(0.3, (0.16, 0.085, 0.04)), (0.55, (0.26, 0.15, 0.075)), (0.8, (0.33, 0.2, 0.1))])
    col = grime(g, tone, 0.5, 2.0)
    col = g.mix(col, (0.03, 0.02, 0.01, 1), g.math("SUBTRACT", 1.0, fac), "MIX")
    rough = g.math("ADD", g.math("MULTIPLY", g.noise(6, 4), 0.3), 0.45)
    h = g.math("ADD", g.math("MULTIPLY", fac, 0.8), g.math("MULTIPLY", grain, 0.2))
    return g.finish(col, rough, h, 0.4)


def plaster():
    g = G("Plaster")
    n = g.noise(5, 12, 0.65)
    tone = g.ramp(n, [(0.35, (0.5, 0.47, 0.42)), (0.65, (0.62, 0.59, 0.53))])
    col = grime(g, tone, 0.45, 2.5)
    stain = g.math("POWER", g.noise(1.5, 3, 0.4), 4.0)
    col = g.mix(col, (0.42, 0.36, 0.26, 1), g.math("MULTIPLY", stain, 1.6, True), "MIX")
    h = g.noise(40, 6, 0.6)
    return g.finish(col, 0.85, h, 0.15)


def wallpaper():
    g = G("Wallpaper")
    # Faded vertical stripes with a small repeating motif, water stains and grime.
    stripe = g.math("SINE", g.math("MULTIPLY", g.u, 2 * math.pi * 12))
    motif = g.voronoi(24)
    base = g.ramp(stripe, [(0.0, (0.28, 0.3, 0.22)), (1.0, (0.36, 0.37, 0.27))])
    col = g.mix(base, (0.45, 0.42, 0.3, 1), g.math("LESS_THAN", motif, 0.12), "MIX")
    col = grime(g, col, 0.55, 2.0)
    stain = g.math("POWER", g.noise(1.2, 4, 0.5), 3.0)
    col = g.mix(col, (0.3, 0.24, 0.14, 1), g.math("MULTIPLY", stain, 2.0, True), "MIX")
    h = g.noise(60, 4, 0.5)
    return g.finish(col, 0.8, h, 0.1)


def tiles():
    g = G("Tiles")
    fac, _ = g.bricks(across=8, rows=8, mortar=0.012, offset=0.0)
    tone = g.ramp(g.noise(8, 3), [(0.3, (0.62, 0.64, 0.62)), (0.7, (0.72, 0.73, 0.7))])
    col = g.mix((0.22, 0.21, 0.19, 1), grime(g, tone, 0.3, 3.0), fac, "MIX")
    rough = g.math("ADD", g.math("MULTIPLY", g.math("SUBTRACT", 1.0, fac), 0.7), 0.18)
    return g.finish(col, rough, fac, 0.5)


def carpet():
    g = G("Carpet")
    n = g.noise(220, 3, 0.8)
    tone = g.ramp(n, [(0.3, (0.07, 0.09, 0.13)), (0.7, (0.12, 0.14, 0.19))])
    col = grime(g, tone, 0.5, 2.0)
    return g.finish(col, 0.95, n, 0.3)


def concrete():
    g = G("Concrete")
    n = g.noise(6, 12, 0.7)
    pits = g.math("LESS_THAN", g.voronoi(90), 0.06)
    tone = g.ramp(n, [(0.3, (0.24, 0.24, 0.23)), (0.7, (0.36, 0.35, 0.33))])
    col = grime(g, g.mix(tone, (0.1, 0.1, 0.1, 1), g.math("MULTIPLY", pits, 0.6), "MIX"), 0.6, 1.5)
    h = g.math("SUBTRACT", n, g.math("MULTIPLY", pits, 0.5))
    return g.finish(col, 0.9, h, 0.35)


def brick():
    g = G("Brick")
    fac, colour = g.bricks(across=4, rows=12, mortar=0.02, offset=0.5)
    vary = g.noise(30, 4)
    tone = g.ramp(vary, [(0.3, (0.24, 0.09, 0.05)), (0.7, (0.36, 0.15, 0.08))])
    col = g.mix((0.35, 0.33, 0.3, 1), grime(g, tone, 0.4, 3.0), fac, "MIX")
    h = g.math("ADD", g.math("MULTIPLY", fac, 0.7), g.math("MULTIPLY", g.noise(80, 3), 0.3))
    return g.finish(col, 0.85, h, 0.6)


def wood():
    g = G("Wood")
    grain = g.noise(2, 10, 0.7, 0.5, scale_v=60)
    tone = g.ramp(grain, [(0.3, (0.13, 0.065, 0.03)), (0.6, (0.22, 0.12, 0.06)), (0.85, (0.3, 0.17, 0.08))])
    col = grime(g, tone, 0.3, 3.0)
    return g.finish(col, 0.55, grain, 0.15)


def fabric():
    g = G("Fabric")
    weave = g.noise(300, 2, 0.5)
    n = g.noise(10, 5)
    tone = g.ramp(n, [(0.3, (0.38, 0.38, 0.38)), (0.7, (0.48, 0.48, 0.48))])
    col = grime(g, tone, 0.4, 2.5)
    return g.finish(col, 0.95, weave, 0.12)


def bake(mat, name):
    plane.data.materials.clear()
    plane.data.materials.append(mat)
    nt = mat.node_tree
    for kind, suffix, colorspace in (("DIFFUSE", "C", "sRGB"), ("ROUGHNESS", "R", "Non-Color"), ("NORMAL", "N", "Non-Color")):
        img = bpy.data.images.new(f"T_{name}_{suffix}", SIZE, SIZE, alpha=False, float_buffer=False)
        img.colorspace_settings.name = colorspace
        tex = nt.nodes.new("ShaderNodeTexImage")
        tex.image = img
        for n in nt.nodes:
            n.select = False
        tex.select = True
        nt.nodes.active = tex
        bpy.context.view_layer.objects.active = plane
        plane.select_set(True)
        if kind == "DIFFUSE":
            bpy.ops.object.bake(type="DIFFUSE", pass_filter={"COLOR"})
        else:
            bpy.ops.object.bake(type=kind)
        img.filepath_raw = os.path.join(OUT, f"T_{name}_{suffix}.png")
        img.file_format = "PNG"
        img.save()
        nt.nodes.remove(tex)
        print("HSII texture:", img.filepath_raw)


for build, name in ((floorboards, "FloorBoards"), (plaster, "Plaster"), (wallpaper, "Wallpaper"), (tiles, "Tiles"),
                    (carpet, "Carpet"), (concrete, "Concrete"), (brick, "Brick"), (wood, "Wood"), (fabric, "Fabric")):
    bake(build(), name)
print("HSII textures: done")
