"""Import the Poly Haven (CC0) props from LocalSources/PolyHaven/<id>/<id>.gltf into /Game/Env/PolyHaven/<id>.

Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
Each glTF keeps its PBR materials and 1k textures. Creators: see CREDITS.md (all CC0).
Logs one line per prop: mesh count, size in cm and material slots, so scale problems show up in the log.
"""
import glob
import os

import unreal

SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "LocalSources", "PolyHaven"))
DEST = "/Game/Env/PolyHaven"
lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

ok, bad = 0, []
for path in sorted(glob.glob(os.path.join(SRC, "*", "*.gltf"))):
    name = os.path.splitext(os.path.basename(path))[0]
    work = DEST + "/" + name
    if lib.does_directory_exist(work):
        lib.delete_directory(work)
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = work
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    meshes = [p for p in lib.list_assets(work, recursive=True) if isinstance(lib.load_asset(p), unreal.StaticMesh)]
    if not meshes:
        unreal.log_error("HSII ph: %s imported no static mesh" % name)
        bad.append(name)
        continue
    for m in meshes:
        mesh = lib.load_asset(m)
        bb = mesh.get_bounding_box()
        size = bb.max - bb.min
        slots = [str(s.get_editor_property("material_slot_name")) for s in mesh.get_editor_property("static_materials")]
        unreal.log("HSII ph: %s mesh=%s size=(%.0f %.0f %.0f) cm slots=%s" % (name, m.split('.')[0].split('/')[-1], size.x, size.y, size.z, slots))
    ok += 1
lib.save_directory(DEST, only_if_is_dirty=True, recursive=True)
unreal.log("HSII ph: %d props imported, failed: %s" % (ok, bad))
