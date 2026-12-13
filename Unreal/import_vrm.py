# Imports every VRoid export in LocalSources/VRM into /Game/Characters/<Name> with VRM4U, then saves.
# Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -AllowCommandletRendering -unattended
# The .vrm files stay local (LocalSources is ignored); only the imported assets enter the project.
import os
import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "LocalSources", "VRM"))
NAMES = ["Ace", "Daniel", "Emma", "Jeremy", "John", "Sam", "Sandra", "Victor", "Willow"]


def material_type():
    # Lit MToon so the torch and the shop lamps light the characters.
    enum = unreal.VRMImportMaterialType
    for key in dir(enum):
        if key.upper().replace("_", "") in ("VRMIMTMTOON", "MTOON"):
            return getattr(enum, key)
    raise RuntimeError("MToon material type not found in %s" % [k for k in dir(enum) if k.isupper()])


def main():
    mat = material_type()
    found = 0
    for name in NAMES:
        path = os.path.join(ROOT, name + ".vrm")
        if not os.path.isfile(path):
            unreal.log_warning("HSII VRM: missing %s" % path)
            continue
        dest = "/Game/Characters/" + name
        result = unreal.VrmImporterBPFunctionLibrary.import_vrm_file_with_editor_defaults(path, dest, mat)
        if result is None:
            unreal.log_error("HSII VRM: import failed for %s" % name)
            continue
        unreal.EditorAssetLibrary.save_directory(dest, only_if_is_dirty=False, recursive=True)
        found += 1
        unreal.log("HSII VRM: imported %s -> %s" % (name, dest))
    unreal.log("HSII VRM: %d of %d imported" % (found, len(NAMES)))


main()
