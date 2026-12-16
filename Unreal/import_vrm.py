# Imports every VRoid export in LocalSources/VRM into /Game/Characters/<Name> with VRM4U, then saves.
# Run it INSIDE a full editor session (the importer syncs the Content Browser, which needs a
# live Slate application - a -run=pythonscript commandlet has none and crashes in
# VRM4ULoader, see Evidence/EmmaRig/import.log):
#   set HSII_VRM_QUIT=1
#   UnrealEditor-Cmd.exe HSII.uproject -ExecCmds="py=<this file>" -unattended -nop4 -nosound -NoSplash
# The .vrm files stay local (LocalSources is ignored); only the imported assets enter the project.
import os
import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "LocalSources", "VRM"))
NAMES = ["Ace", "Daniel", "Emma", "Jeremy", "John", "Sam", "Sandra", "Victor", "Willow"]


def material_type():
    enum = unreal.VRMImportMaterialType
    names = {key.upper().replace("_", ""): key for key in dir(enum)}
    for mode in ("SSSPROFILE", "GLTF"):
        for prefix in ("VRMIMT", ""):
            key = names.get(prefix + mode)
            if key:
                unreal.log("VRM material selection: " + key)
                return getattr(enum, key)
    raise RuntimeError("Neither SSSProfile nor glTF is available")


def main():
    mat = material_type()
    found = 0
    for name in NAMES:
        path = os.path.join(ROOT, name + ".vrm")
        if not os.path.isfile(path):
            unreal.log_warning("HSII VRM: missing %s" % path)
            continue
        # VRM4U takes the full object path of its asset-list object; the meshes, skeleton,
        # materials and textures are generated beside it, in the same folder.
        folder = "/Game/Characters/" + name
        dest = folder + "/" + name
        result = unreal.VrmImporterBPFunctionLibrary.import_vrm_file_with_editor_defaults(path, dest, mat)
        if result is None:
            unreal.log_error("HSII VRM: import failed for %s" % name)
            continue
        found += 1
        if not unreal.EditorAssetLibrary.save_directory(folder, only_if_is_dirty=False, recursive=True):
            unreal.log_error("HSII VRM: saving failed under %s" % folder)
        assets = unreal.EditorAssetLibrary.list_assets(folder, recursive=True, include_folder=False)
        unreal.log("HSII VRM: imported %s -> %s (%d assets saved)" % (name, folder, len(assets)))
    unreal.log("HSII VRM: %d of %d imported" % (found, len(NAMES)))


main()

# Close the editor only for the scripted launch above; running this from the editor's own
# Python console leaves the editor open.
if os.environ.get("HSII_VRM_QUIT") == "1":
    unreal.SystemLibrary.quit_editor()
