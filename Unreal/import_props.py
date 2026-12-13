# Import the Blender-made props (Tools/blender/*.py -> Unreal/Saved/Blender/*.fbx) into /Game/Env/Props.
# Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
# Materials are not imported: the game assigns its own finishes by material slot name.
import glob
import os

import unreal

SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), "Saved", "Blender"))
DEST = "/Game/Env/Props"

tasks = []
for path in sorted(glob.glob(os.path.join(SRC, "SM_*.fbx"))):
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_materials = False
    options.import_textures = False
    options.import_as_skeletal = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.generate_lightmap_u_vs = False
    options.static_mesh_import_data.auto_generate_collision = True
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = DEST
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = options
    tasks.append(task)

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
    unreal.log("HSII props: %s -> %s" % (os.path.basename(task.filename), list(task.imported_object_paths)))
unreal.log("HSII props: %d imported" % sum(1 for t in tasks if t.imported_object_paths))
