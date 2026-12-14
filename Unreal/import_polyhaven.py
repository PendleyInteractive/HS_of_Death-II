# Import the Poly Haven CC0 set (https://polyhaven.com) that makes the house photographic.
#  1. Scanned 2K surfaces -> /Game/Env/Textures/T_PH<Name>_{C,R,N}, used by M_Surface like the baked sets.
#  2. Furniture normalised by Tools/blender/polyhaven_props.py (Unreal/Saved/PolyHaven/SM_*.glb, PBR textures
#     embedded) -> /Game/Env/PropsPH/SM_*. The game prefers these over /Game/Env/Props of the same name.
# Run: UnrealEditor-Cmd HSII.uproject -run=pythonscript -script=import_polyhaven.py -- <Downloads-PolyHaven dir>
# Set HSII_PH_ONLY=SM_A,SM_B to import only those meshes (surfaces are re-imported either way).
import glob
import os
import shutil
import sys

import unreal

SRC = next((a for a in sys.argv[1:] if os.path.isdir(a)), r"C:\Users\young\Documents\UnrealDev\Downloads-PolyHaven")
HERE = os.path.dirname(os.path.abspath(__file__))
STAGE = os.path.join(HERE, "Saved", "PolyHavenTex")
GLB = os.path.join(HERE, "Saved", "PolyHaven")
TEX = "/Game/Env/Textures"
PROPS = "/Game/Env/PropsPH"
SURFACES = {
    "PHFloor": "old_wood_floor", "PHWallpaper": "decrepit_wallpaper", "PHCarpet": "dirty_carpet",
    "PHPlaster": "white_plaster_rough_01", "PHTile": "worn_tile_floor", "PHWallTile": "dirty_tiles",
    "PHConcrete": "concrete_floor_worn_001", "PHWornPlaster": "worn_plaster_wall",
    "PHCellarWall": "concrete_wall_004", "PHFabric": "fabric_pattern_05", "PHPlanks": "worn_planks",
    "PHPeeling": "peeling_painted_wall",
    # Second set: plain painted walls, parquet and laminate, white wall tiles and kitchen floor tiles.
    "PHPaint": "plastered_wall_04", "PHBeige": "beige_wall_001", "PHParquet": "herringbone_parquet",
    "PHLaminate": "laminate_floor_02", "PHWhiteTile": "long_white_tiles", "PHKitchenTile": "floor_tiles_06",
}
MAPS = {"C": "diff", "R": "rough", "N": "nor_dx"}

lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
failures = []

# 1. Surfaces.
os.makedirs(STAGE, exist_ok=True)
tasks = []
for name, stem in SURFACES.items():
    for key, suffix in MAPS.items():
        src = os.path.join(SRC, stem, f"{stem}_{suffix}_2k.jpg")
        if not os.path.isfile(src):
            failures.append(src)
            continue
        dst = os.path.join(STAGE, f"T_{name}_{key}.jpg")
        shutil.copyfile(src, dst)
        t = unreal.AssetImportTask()
        t.filename, t.destination_path, t.automated, t.replace_existing, t.save = dst, TEX, True, True, False
        tasks.append(t)
tools.import_asset_tasks(tasks)
count = 0
for t in tasks:
    name = os.path.splitext(os.path.basename(t.filename))[0]
    tex = unreal.load_asset(f"{TEX}/{name}")
    if not tex:
        failures.append(name)
        continue
    if name.endswith("_N"):
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
    elif name.endswith("_R"):
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property("srgb", False)
    lib.save_loaded_asset(tex)
    count += 1
unreal.log(f"HSII_PH textures {count} of {len(SURFACES) * 3}")

# 2. Furniture.
meshes = 0
ONLY = set(filter(None, os.environ.get("HSII_PH_ONLY", "").split(",")))
for path in sorted(glob.glob(os.path.join(GLB, "SM_*.glb"))):
    name = os.path.splitext(os.path.basename(path))[0]
    if ONLY and name not in ONLY:
        continue
    folder = f"{PROPS}/{name}_Parts"
    if lib.does_directory_exist(folder):
        lib.delete_directory(folder)
    if lib.does_asset_exist(f"{PROPS}/{name}"):
        lib.delete_asset(f"{PROPS}/{name}")
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing, t.save = path, folder, True, True, True
    tools.import_asset_tasks([t])
    found = [p for p in lib.list_assets(folder, recursive=True)
             if isinstance(lib.load_asset(p), unreal.StaticMesh)]
    if len(found) != 1:
        failures.append(f"{name}: {len(found)} static meshes")
        continue
    mesh = lib.load_asset(found[0])
    unreal.EditorStaticMeshLibrary.remove_collisions(mesh)
    unreal.EditorStaticMeshLibrary.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
    lib.save_loaded_asset(mesh)
    if not lib.rename_asset(found[0], f"{PROPS}/{name}"):
        failures.append(f"{name}: rename failed")
        continue
    box = mesh.get_bounding_box()
    unreal.log(f"HSII_PH mesh {name} materials={len(mesh.static_materials)} bounds={box.min} .. {box.max}")
    meshes += 1
unreal.log(f"HSII_PH meshes {meshes}")
for f in failures:
    unreal.log_error(f"HSII_PH missing {f}")
