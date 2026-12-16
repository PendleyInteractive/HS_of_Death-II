# Import the procedural oil paintings (Tools/textures/paintings.py -> Unreal/Saved/Paintings/T_Painting_*.png)
# into /Game/Env/Paintings. The game shows them through M_Picture in the house's picture frames (Shop.cpp, "Frame").
# Run: UnrealEditor-Cmd HSII.uproject -run=pythonscript -script=import_paintings.py
import glob
import os

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "Saved", "Paintings")
DEST = "/Game/Env/Paintings"
lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

tasks = []
for path in sorted(glob.glob(os.path.join(SRC, "T_Painting_*.png"))):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.automated, t.replace_existing, t.save = path, DEST, True, True, True
    tasks.append(t)
tools.import_asset_tasks(tasks)
count = 0
for t in tasks:
    name = os.path.splitext(os.path.basename(t.filename))[0]
    tex = lib.load_asset(f"{DEST}/{name}")
    if not tex:
        unreal.log_error(f"HSII_PAINTING missing {name}")
        continue
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    lib.save_loaded_asset(tex)
    count += 1
unreal.log(f"HSII_PAINTING imported {count}")
