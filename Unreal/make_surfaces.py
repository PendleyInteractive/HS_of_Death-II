# Import the Blender-baked textures (Unreal/Saved/Textures/T_<Name>_{C,R,N}.png) and build M_Surface,
# a world-aligned (triplanar) material, so scaled boxes and props need no UVs and textures keep their size.
# Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
import glob
import os

import unreal

SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), "Saved", "Textures"))
TEX = "/Game/Env/Textures"
MAT = "/Game/Env/M_Surface"
tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary

# 1. Textures.
tasks = []
for path in sorted(glob.glob(os.path.join(SRC, "T_*_*.png"))):
    t = unreal.AssetImportTask()
    t.filename = path
    t.destination_path = TEX
    t.automated = True
    t.replace_existing = True
    t.save = False
    tasks.append(t)
tools.import_asset_tasks(tasks)
count = 0
for path in sorted(glob.glob(os.path.join(SRC, "T_*_*.png"))):
    name = os.path.splitext(os.path.basename(path))[0]
    tex = unreal.load_asset(f"{TEX}/{name}")
    if not tex:
        unreal.log_error(f"HSII surfaces: {name} failed to import")
        continue
    if name.endswith("_N"):
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
    elif name.endswith("_R"):
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property("srgb", False)
    lib.save_loaded_asset(tex)
    count += 1
unreal.log(f"HSII surfaces: {count} textures")

# 2. Material.
if lib.does_asset_exist(MAT):
    lib.delete_asset(MAT)
mat = tools.create_asset("M_Surface", "/Game/Env", unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("tangent_space_normal", False)  # WorldAlignedNormal gives a world-space normal
mat.set_editor_property("used_with_instanced_static_meshes", True)  # Detail() batches scenery as instances


def expr(cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def tex_param(name, default, sampler, y):
    e = expr(unreal.MaterialExpressionTextureObjectParameter, -900, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("texture", unreal.load_asset(f"{TEX}/{default}"))
    e.set_editor_property("sampler_type", sampler)
    return e


def scalar(name, value, x, y):
    e = expr(unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


def vector(name, value, x, y):
    e = expr(unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


aligned = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture")
aligned_n = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal")

size = scalar("Size", 200.0, -1200, 500)
one = expr(unreal.MaterialExpressionConstant3Vector, -1200, 620)
one.set_editor_property("constant", unreal.LinearColor(1, 1, 1, 1))
size3 = expr(unreal.MaterialExpressionMultiply, -1000, 560)
mel.connect_material_expressions(size, "", size3, "A")
mel.connect_material_expressions(one, "", size3, "B")


def project(texture, fn, y):
    call = expr(unreal.MaterialExpressionMaterialFunctionCall, -600, y)
    call.set_editor_property("material_function", fn)
    mel.connect_material_expressions(texture, "", call, "TextureObject")
    mel.connect_material_expressions(size3, "", call, "TextureSize")
    return call


color = project(tex_param("Color", "T_Plaster_C", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, 0), aligned, 0)
rough = project(tex_param("Rough", "T_Plaster_R", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, 300), aligned, 300)
normal = project(tex_param("Normal", "T_Plaster_N", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 700), aligned_n, 700)

tint = vector("Tint", unreal.LinearColor(1, 1, 1, 1), -400, -150)
base = expr(unreal.MaterialExpressionMultiply, -200, 0)
mel.connect_material_expressions(color, "XYZ Texture", base, "A")
mel.connect_material_expressions(tint, "", base, "B")
mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)

mask = expr(unreal.MaterialExpressionComponentMask, -400, 300)
mask.set_editor_property("r", True)
mel.connect_material_expressions(rough, "XYZ Texture", mask, "")
rscale = scalar("RoughScale", 1.0, -400, 420)
r = expr(unreal.MaterialExpressionMultiply, -200, 300)
mel.connect_material_expressions(mask, "", r, "A")
mel.connect_material_expressions(rscale, "", r, "B")
mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)

mel.connect_material_property(normal, "XYZ Texture", unreal.MaterialProperty.MP_NORMAL)

glow = vector("Glow", unreal.LinearColor(0, 0, 0, 1), -200, 500)
mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

mel.recompile_material(mat)
lib.save_loaded_asset(mat)
unreal.log("HSII surfaces: M_Surface built")
