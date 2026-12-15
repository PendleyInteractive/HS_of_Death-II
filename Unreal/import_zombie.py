"""Import the zombie (Tony Flanagan, Fab, CC BY 4.0; see CREDITS.md) into /Game/Env/Creatures/Zombie.

Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -AllowCommandletRendering
Source: Unreal/Saved/Creatures/Zombie10.glb, made by Tools/blender/zombie_prep.py.
Makes SK_Zombie (+ skeleton, materials, textures) and one AnimSequence per action, renamed A_Zombie_<Action>.
"""
import os

import unreal

ROOT = os.path.abspath(os.path.dirname(__file__))
SRC = os.path.join(ROOT, "Saved", "Creatures", "Zombie10.glb")
DEST = "/Game/Env/Creatures/Zombie"
lib = unreal.EditorAssetLibrary


def log(msg):
    unreal.log("HSII zombie: " + msg)


if lib.does_directory_exist(DEST):
    lib.delete_directory(DEST)

params = unreal.ImportAssetParameters()
params.is_automated = True
src = unreal.InterchangeManager.create_source_data(SRC)
unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(DEST + "/Import", src, params)

found = {}
for p in lib.list_assets(DEST, recursive=True):
    a = lib.load_asset(p)
    found.setdefault(type(a).__name__, []).append(p.split(".")[0])
log("imported %s" % {k: len(v) for k, v in found.items()})

meshes = found.get("SkeletalMesh", [])
if len(meshes) != 1:
    raise RuntimeError("expected one skeletal mesh, got %s" % meshes)
lib.rename_asset(meshes[0], DEST + "/SK_Zombie")
mesh = lib.load_asset(DEST + "/SK_Zombie")

for p in found.get("AnimSequence", []):
    name = p.rsplit("/", 1)[1]
    # Interchange names clips <file>_Anim_<action> or <action>; keep only the action.
    action = name.split("_Anim_")[-1].replace("Armature_", "").replace("Armature|", "").replace("Zombie10", "").replace("_", "")
    lib.rename_asset(p, DEST + "/A_Zombie_" + action)
    seq = lib.load_asset(DEST + "/A_Zombie_" + action)
    log("anim A_Zombie_%s length=%.2fs" % (action, seq.get_play_length()))

for p in found.get("Texture2D", []):
    t = lib.load_asset(p)
    t.set_editor_property("max_texture_size", 1024)

bb = mesh.get_bounds().box_extent
log("SK_Zombie extent=(%.1f %.1f %.1f) cm slots=%d" % (bb.x * 2, bb.y * 2, bb.z * 2, len(mesh.get_editor_property("materials"))))
lib.save_directory(DEST, only_if_is_dirty=False, recursive=True)
log("done")
