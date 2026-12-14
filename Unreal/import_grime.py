# Import the procedural grime decals (Tools/textures/grime_decals.py -> Unreal/Saved/Grime/T_Grime*.png) and build
# /Game/Env/Decals/M_Grime: a translucent deferred decal. Parameters: Grime (RGBA texture, alpha is the mask),
# Tint (multiplies the colour) and Opacity. The game makes one instance per decal (Shop.cpp, "Grime").
# Run: UnrealEditor-Cmd HSII.uproject -run=pythonscript -script=import_grime.py
import glob
import os

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "Saved", "Grime")
DEST = "/Game/Env/Decals"
lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

tasks = []
for path in sorted(glob.glob(os.path.join(SRC, "T_Grime*.png"))):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing, t.save = path, DEST, True, True, True
    tasks.append(t)
tools.import_asset_tasks(tasks)
textures = []
for t in tasks:
    name = os.path.splitext(os.path.basename(t.filename))[0]
    tex = lib.load_asset(f"{DEST}/{name}")
    if not tex:
        unreal.log_error(f"HSII_GRIME missing {name}")
        continue
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    lib.save_loaded_asset(tex)
    textures.append(tex)
unreal.log(f"HSII_GRIME textures {len(textures)}")

if lib.does_asset_exist(f"{DEST}/M_Grime"):
    lib.delete_asset(f"{DEST}/M_Grime")
mat = tools.create_asset("M_Grime", DEST, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
tex = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
tex.set_editor_property("parameter_name", "Grime")
tex.set_editor_property("texture", textures[0])
tint = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, 300)
tint.set_editor_property("parameter_name", "Tint")
tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
opacity = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 450)
opacity.set_editor_property("parameter_name", "Opacity")
opacity.set_editor_property("default_value", 1.0)
colour = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -350, 0)
mel.connect_material_expressions(tex, "RGB", colour, "A")
mel.connect_material_expressions(tint, "", colour, "B")
mask = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -350, 250)
mel.connect_material_expressions(tex, "A", mask, "A")
mel.connect_material_expressions(opacity, "", mask, "B")
rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -350, 450)
rough.set_editor_property("r", 0.85)
mel.connect_material_property(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY)
mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
try:
    mel.recompile_material(mat)
except RuntimeError as e:  # commandlets run without a renderer; the cook compiles the shaders
    unreal.log(f"HSII_GRIME shaders left to the cook ({e})")
lib.save_loaded_asset(mat)
unreal.log(f"HSII_GRIME material {mat.get_path_name()} domain={mat.get_editor_property('material_domain')}")
