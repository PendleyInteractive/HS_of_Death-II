"""Import the Blender figure meshes (Tools/blender/wraith.py -> Unreal/Saved/Wraith) into /Game/Env/Figures.
Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
Materials are not imported: the game maps the Flesh and Eye slots to its own finishes."""
from pathlib import Path
import unreal

SRC = Path(__file__).resolve().parent / "Saved" / "Wraith"
DEST = "/Game/Env/Figures"
tasks = []
for fbx in sorted(SRC.glob("SM_*.fbx")):
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_materials = False
    options.import_textures = False
    options.import_as_skeletal = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.generate_lightmap_u_vs = False
    options.static_mesh_import_data.auto_generate_collision = False
    task = unreal.AssetImportTask()
    task.filename = str(fbx)
    task.destination_path = DEST
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = options
    tasks.append(task)
if not tasks:
    raise FileNotFoundError(SRC)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
    for path in task.imported_object_paths:
        mesh = unreal.EditorAssetLibrary.load_asset(path)
        slots = [str(s.get_editor_property("material_slot_name")) for s in mesh.get_editor_property("static_materials")]
        box = mesh.get_bounding_box()
        unreal.log("HSII_FIGURE %s slots=%s bounds=%s..%s" % (path, slots, box.min, box.max))
