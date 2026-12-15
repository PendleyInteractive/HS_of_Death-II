"""Import the RenderHub props (Tools/blender/rh_props.py -> Unreal/Saved/RenderHub/RH_*.glb) into /Game/Env/Props.

Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
Each GLB keeps its own PBR materials and textures (under /Game/Env/Props/RH/<name>). Creators: see CREDITS.md.
"""
import glob
import os

import unreal

SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), "Saved", "RenderHub"))
DEST = "/Game/Env/Props"
lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

done = 0
for path in sorted(glob.glob(os.path.join(SRC, "RH_*.glb"))):
    name = os.path.splitext(os.path.basename(path))[0]
    work = DEST + "/RH/" + name
    # Start clean so textures from an earlier import do not linger.
    if lib.does_asset_exist(DEST + "/" + name):
        lib.delete_asset(DEST + "/" + name)
    if lib.does_directory_exist(work):
        lib.delete_directory(work)
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = work
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    paths = list(task.imported_object_paths)
    # Interchange may also list assets it only touched; find the mesh in the work folder.
    meshes = [p for p in lib.list_assets(work, recursive=True) if isinstance(lib.load_asset(p), unreal.StaticMesh)]
    unreal.log("HSII rh: %s imported %d objects, meshes=%s" % (name, len(paths), meshes))
    if len(meshes) != 1:
        unreal.log_error("HSII rh: %s expected one static mesh, got %s" % (name, meshes))
        continue
    target = DEST + "/" + name
    if lib.does_asset_exist(target):
        lib.delete_asset(target)
    mesh_path = meshes[0].split(".")[0]
    if mesh_path != target and not lib.rename_asset(mesh_path, target):
        unreal.log_error("HSII rh: could not move %s to %s" % (mesh_path, target))
        continue
    mesh = lib.load_asset(target)
    slots = [str(s.get_editor_property("material_slot_name")) + "=" + (s.get_editor_property("material_interface").get_name() if s.get_editor_property("material_interface") else "None")
             for s in mesh.get_editor_property("static_materials")]
    bb = mesh.get_bounding_box()
    size = bb.max - bb.min
    unreal.log("HSII rh: %s size=(%.1f %.1f %.1f) cm slots=%s" % (name, size.x, size.y, size.z, slots))
    lib.save_asset(target)
    done += 1

lib.save_directory(DEST, only_if_is_dirty=True, recursive=True)
unreal.log("HSII rh: %d meshes ready" % done)
